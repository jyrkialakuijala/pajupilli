// The singer's line's checks (src/singline.h; SingerDesign.md 3), run by tools/test.py sing_line:
//   g++ -O2 -std=c++17 -Isrc tools/singlinetest.cc src/singline.cc -o singlinetest && ./singlinetest
// Prints a line a check ("ok" or "FAIL"); its exit status is the number failed.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "singline.h"

using namespace pajupilli;

static int failed = 0;
static void check(const char* name, bool ok, const char* fmt, double a = 0, double b = 0, double c = 0, double d = 0) {
  char buf[256];
  std::snprintf(buf, sizeof buf, fmt, a, b, c, d);
  std::printf("%s  %s: %s\n", ok ? "ok  " : "FAIL", name, buf);
  failed += !ok;
}

int main() {
  // The step is exact: one of 0.5 s equals a hundred of 5 ms, for every damping; a step of a thousand tau is calm.
  for (double zeta : {0.5, 0.85, 1.0, 2.0}) {
    double x = 0, v = 0, y = 0, w = 0;
    lineStep(&x, &v, 1, 0.1, zeta, 0.5);
    for (int k = 0; k < 100; ++k) lineStep(&y, &w, 1, 0.1, zeta, 0.005);
    char name[80];
    std::snprintf(name, sizeof name, "the step exact at zeta %.2f (one step of 0.5 s against a hundred)", zeta);
    check(name, std::fabs(x - y) < 1e-9 && std::fabs(v - w) < 1e-8, "x %.9f against %.9f", x, y);
    double a = 0, b = 3;
    lineStep(&a, &b, 1, 1e-4, zeta, 0.1);
    std::snprintf(name, sizeof name, "a stiff row is calm at zeta %.2f (a step of a thousand tau)", zeta);
    check(name, std::fabs(a - 1) < 1e-6 && std::fabs(b) < 1e-3, "x %.6f v %.6f", a, b);
  }
  // Critical damping never overshoots, zeta 0.85 a little: the "aimed past the note".
  {
    double x = 0, v = 0, top = 0, y = 0, w = 0, top2 = 0;
    for (int k = 0; k < 400; ++k) {
      lineStep(&x, &v, 1, 0.05, 1.0, 0.005);
      lineStep(&y, &w, 1, 0.05, 0.85, 0.005);
      top = std::max(top, x), top2 = std::max(top2, y);
    }
    check("zeta 1 does not overshoot, zeta 0.85 by under 1 %", top <= 1 + 1e-9 && top2 > 1.0005 && top2 < 1.01, "tops %.5f and %.5f", top, top2);
  }
  // A gesture: the row at its target when the window's own time begins (preparation 1), back at rest after.
  {
    SingLine l;
    LineGesture g;
    g.row = LineRow::kOpen;
    g.from = 1, g.to = 2, g.target = 0.9f;
    l.add(g);
    l.solve(0, 4, 0, 0);
    const float rest = lineRow(LineRow::kOpen).rest;
    const float before = l.at(LineRow::kOpen, 0.5), on = l.at(LineRow::kOpen, 1.0), mid = l.at(LineRow::kOpen, 1.5), after = l.at(LineRow::kOpen, 3.5);
    check("a gesture: at rest before, near its target on time, there in the middle, at rest after",
          std::fabs(before - rest) < 0.01 && on - rest > 0.55 * (0.9 - rest) && std::fabs(mid - 0.9) < 0.02 && std::fabs(after - rest) < 0.01,
          "%.3f %.3f %.3f %.3f", before, on, mid, after);
    // Preparation 0: it starts on time and arrives late.
    SingLine m;
    g.prep = 0;
    m.add(g);
    m.solve(0, 4, 0, 0);
    check("preparation 0 starts on time (a written hairpin is not begun early)", std::fabs(m.at(LineRow::kOpen, 0.98) - rest) < 0.005 && m.at(LineRow::kOpen, 1.0) < on - 0.2,
          "%.3f at its beginning against %.3f prepared", m.at(LineRow::kOpen, 1.0), on);
  }
  // Two gestures on one row share it by strength.
  {
    SingLine l;
    LineGesture a, b;
    a.row = b.row = LineRow::kPress;
    a.from = b.from = 0.5, a.to = b.to = 3;
    a.target = 1, b.target = -1, a.alpha = 3, b.alpha = 1;
    l.add(a);
    l.add(b);
    l.solve(0, 3, 0, 0);
    const double want = (3 * 1 + 1 * -1) / 4.0;
    check("overlap is blending (strengths 3 and 1 on +1 and -1)", std::fabs(l.at(LineRow::kPress, 2) - want) < 0.005, "%.3f, wanted %.3f", l.at(LineRow::kPress, 2), want);
  }
  // A gesture's own stiffness: a slow one and a snapped one are the same mechanism.
  {
    SingLine l, m;
    LineGesture g;
    g.row = LineRow::kPitch;
    g.from = 1, g.to = 9, g.target = 200, g.prep = 0, g.tau = 1.0f;
    l.add(g);
    g.tau = 0.01f;
    m.add(g);
    l.solve(0, 9, 0, 0);
    m.solve(0, 9, 0, 0);
    check("a gesture's own speed: tau 1 s is half way after 1.7 s, tau 10 ms there in 60 ms",
          std::fabs(l.at(LineRow::kPitch, 2.7) - 100) < 12 && m.at(LineRow::kPitch, 1.06) > 190, "%.0f c and %.0f c", l.at(LineRow::kPitch, 2.7), m.at(LineRow::kPitch, 1.06));
  }
  // A path is followed: a hairpin is a smooth S, no corner.
  {
    SingLine l;
    LineGesture g;
    g.row = LineRow::kLevel;
    g.from = 0, g.to = 6, g.prep = 0;
    g.path = {{0, 0.3f}, {1, 0.3f}, {3, 0.8f}, {6, 0.8f}};
    l.add(g);
    l.solve(0, 6, 0, 0);
    double worst = 0;
    for (double t = 0.5; t < 5.9; t += 0.005) worst = std::max(worst, std::fabs(double(l.speed(LineRow::kLevel, t + 0.005)) - l.speed(LineRow::kLevel, t)));
    check("a hairpin: followed (half way at its middle, lagging by the row's own delay), its slope without a step",
          std::fabs(l.at(LineRow::kLevel, 2.0 + 2 * lineRow(LineRow::kLevel).tauUp) - 0.55) < 0.01 && std::fabs(l.at(LineRow::kLevel, 5) - 0.8) < 0.01 && worst < 0.02,
          "%.3f at the middle, %.3f after, the slope's largest change a step %.4f /s", l.at(LineRow::kLevel, 2.0 + 2 * lineRow(LineRow::kLevel).tauUp), l.at(LineRow::kLevel, 5), worst);
  }
  // A jump: nothing before it, all of it at once.
  {
    SingLine l;
    LineGesture a, b;
    a.row = b.row = LineRow::kLevel;
    a.from = 0, a.to = 2, a.target = 0.8f, a.prep = 0, a.edge = 0.001f;
    b.from = 2, b.to = 4, b.target = 0.3f, b.prep = 0, b.edge = 0.001f;
    l.add(a);
    l.add(b);
    LineJump j;
    j.row = LineRow::kLevel, j.at = 2, j.value = 0.3f;
    l.add(j);
    l.solve(0, 4, 0, 0);
    const float before = l.at(LineRow::kLevel, 1.99), after = l.at(LineRow::kLevel, 2.005), later = l.at(LineRow::kLevel, 2.08);
    check("a jump (subito p): nothing falls before it, the row there within a step, and stays", std::fabs(before - 0.8) < 0.01 && std::fabs(after - 0.3) < 0.02 && std::fabs(later - 0.3) < 0.02,
          "%.3f before, %.3f after, %.3f at 80 ms", before, after, later);
    // ... and without the jump the row rounds it (what the jump is for).
    SingLine m;
    m.add(a);
    m.add(b);
    m.solve(0, 4, 0, 0);
    check("... without the jump the same change is rounded", m.at(LineRow::kLevel, 2.02) > 0.6, "%.3f 20 ms after", m.at(LineRow::kLevel, 2.02));
    // A row that may not jump refuses one.
    SingLine n;
    LineJump k;
    k.row = LineRow::kTension, k.at = 1, k.value = 1;
    n.add(k);
    check("a row not declared to jump takes none", n.jumps().empty(), "%d jumps", double(n.jumps().size()));
  }
  // Two speeds: the emphasis up at once, down slowly.
  {
    SingLine l;
    LineGesture g;
    g.row = LineRow::kEmphasis;
    g.from = 1, g.to = 2, g.target = 1, g.prep = 0, g.edge = 0.002f;
    l.add(g);
    l.solve(0, 4, 0, 0);
    const float rest = lineRow(LineRow::kEmphasis).rest;
    const float up = l.at(LineRow::kEmphasis, 1.05), down = l.at(LineRow::kEmphasis, 2.05);
    check("two speeds: the emphasis up within 50 ms, a third of the way down after 50 ms", up > 0.9 && down > rest + 0.55 * (1 - rest) && l.at(LineRow::kEmphasis, 2.6) < rest + 0.02,
          "%.3f, %.3f, %.3f at 0.6 s", up, down, l.at(LineRow::kEmphasis, 2.6));
  }
  // The wander: small, each singer's own, the same at every solving.
  {
    SingLine a, b, c;
    a.solve(0, 60, 1);
    b.solve(0, 60, 1);
    c.solve(0, 60, 2);
    double sum = 0, sq = 0, same = 0, other = 0;
    int n = 0;
    const float rest = lineRow(LineRow::kLevel).rest;
    for (double t = 5; t < 60; t += 0.05, ++n) {
      const double x = a.at(LineRow::kLevel, t) - rest;
      sum += x, sq += x * x;
      same = std::max(same, std::fabs(double(a.at(LineRow::kLevel, t)) - b.at(LineRow::kLevel, t)));
      other += std::fabs(double(a.at(LineRow::kLevel, t)) - c.at(LineRow::kLevel, t));
    }
    const double sd = std::sqrt(sq / n - (sum / n) * (sum / n)), size = lineRow(LineRow::kLevel).noise;
    check("the wander: of its size (0.5 .. 1.5 x), the same at every solving, another singer's its own", sd > 0.5 * size && sd < 1.5 * size && same == 0 && other / n > 0.3 * size,
          "sd %.4f of %.4f, two solvings apart by %.1g, two singers by %.4f", sd, size, same, other / n);
    SingLine d;
    d.solve(0, 10, 1, 0);
    check("a row nothing acts on is not solved and reads its rest value", !d.active(LineRow::kLevel) && d.at(LineRow::kLevel, 3) == rest && d.at(LineRow::kTurn, 3) == 0, "%.2f", d.at(LineRow::kLevel, 3));
  }
  // A weak gesture goes part of the way: the rest value keeps the share it leaves.
  {
    SingLine l;
    LineGesture g;
    g.row = LineRow::kRing;
    g.from = 1, g.to = 3, g.target = 1, g.alpha = 0.5f;
    l.add(g);
    l.solve(0, 3, 0, 0);
    const float rest = lineRow(LineRow::kRing).rest;
    check("a gesture of strength 0.5 goes half way from the rest value", std::fabs(l.at(LineRow::kRing, 2.5) - 0.5 * (rest + 1)) < 0.005, "%.3f", l.at(LineRow::kRing, 2.5));
  }
  // A coupling: one row leans another; no rings.
  {
    SingLine l;
    LineGesture g;
    g.row = LineRow::kTension;
    g.from = 1, g.to = 5, g.target = 1, g.tau = 0.1f;
    l.add(g);
    const bool ok = l.couple(LineRow::kTension, LineRow::kLevel, 0.1f), ring = l.couple(LineRow::kLevel, LineRow::kTension, 0.1f);
    l.solve(0, 14, 0, 0);
    const float rest = lineRow(LineRow::kLevel).rest;
    check("a coupling: the tension at 1 leans the level by its gain, and lets go; a ring is refused",
          ok && !ring && std::fabs(l.at(LineRow::kLevel, 4) - rest - 0.1) < 0.005 && std::fabs(l.at(LineRow::kLevel, 13.5) - rest) < 0.005,
          "%.3f under tension, %.3f after", l.at(LineRow::kLevel, 4), l.at(LineRow::kLevel, 13.5));
  }
  // The range holds.
  {
    SingLine l;
    LineGesture g;
    g.row = LineRow::kAir;
    g.from = 0, g.to = 2, g.target = 5;
    l.add(g);
    l.solve(0, 2, 0, 0);
    check("a row stays in its range", l.at(LineRow::kAir, 1.5) <= 1, "%.3f", l.at(LineRow::kAir, 1.5));
  }
  return failed;
}
