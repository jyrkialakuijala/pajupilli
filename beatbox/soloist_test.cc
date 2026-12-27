// Checks the soloist's composing alone (soloist.h, solohands.h), 3000 phrases for each setting: g++ -O2 -std=c++17 -o build/soloist_test soloist_test.cc && build/soloist_test
#include <chrono>
#include <cstdio>

#include "../src/rng.h"
#include "solohands.h"
#include "soloist.h"

using namespace beatbox;
using Solo = Soloist<pajupilli::Rng>;
static int failed = 0;
static void check(bool ok, const char* what, double a = 0, double b = 0, double c = 0) { failed += !ok; std::printf(ok ? "ok   " : "FAIL "), std::printf(what, a, b, c), std::puts(""); }

int main() {
  auto fits = [](int s, int d) { const int c = ((d - (s < 16 ? 0 : 3)) % 7 + 7) % 7; return c == 0 || c == 2 || c == 4 ? 1.0f : c == 3 || c == 6 ? 0.3f : 0.6f; };
  auto step = [&](Solo& z, int i) { z.hear(i & 3, fits), z.think(48, 16); };
  auto start = [&](Solo& z) { z.begin(7); for (int j = 0; j < 4; ++j) z.hear(j, fits); for (int i = 0; i < 12; ++i) z.think(100, 0); };
  {
    Solo z;
    Reading y;
    y.fill(1);
    for (int k = 0; k < 30; ++k) y = z.stepped(y, nullptr, {}, 0);
    float m = 0;
    for (float x : y) m = std::max(m, std::fabs(x));
    check(m < 1e-3, "the equation let alone comes to rest: %.1e after 30 phrases", m);
  }
  double before = 0;
  for (const float vary : {0.0f, 0.5f, 1.0f}) {
    Solo z;
    z.rng.reseed(7), z.vary = vary, z.wild = 0.35f, start(z);
    const int n = 3000;
    int kinds[kSoloKinds] = {}, wrong = 0, played = 0, ends = 0, back = 0;
    double len[Solo::kSizes] = {}, notes = 0, home = 0, apart = 0, least = 9, top = 0, last = 0;
    const auto t0 = std::chrono::steady_clock::now();
    for (int k = 0; k < n; ++k) {
      const Phrase p = z.take();
      for (int i = 0; i < 32; ++i) step(z, i);
      ++kinds[z.way.kind];
      if (z.lastApart > 0) ++back, apart += z.lastApart, least = std::min(least, double(z.lastApart));
      if (z.way.kind >= kPause || p.empty()) continue;
      ++played, ++ends, home += fits(p.back().step, p.back().degree) == 1, last += z.touch.back().tension;
      for (size_t i = 0; i < p.size(); ++i) {
        ++notes;
        for (int s = 0; s < Solo::kSizes; ++s) len[s] += p[i].len == (int[]){1, 2, 3, 4, 6, 8, 12, 16}[s];
        wrong += p[i].step < 0 || p[i].step + p[i].len > 32 || p[i].degree < -1 || p[i].degree > 12 || (i && p[i].step < p[i - 1].step + p[i - 1].len);
        if (z.touch[i].climax) top += z.touch[i].tension;
      }
    }
    const double ms = 1e3 * std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / n / 32;
    std::printf("Reinterpret %.1f, %.1f notes a phrase, %.3f ms a step; new %d, from before %d, A again %d, B %d, pauses %d, risers %d, clusters %d, held notes over them %d\n", vary, notes / played, ms, kinds[0], kinds[1], kinds[2], kinds[3], kinds[4], kinds[5], kinds[6], kinds[7]);
    check(wrong == 0, "no note outside its phrase, its range or over another");
    check(len[1] > 0.36 * notes && len[1] < 0.52 * notes && len[5] < 0.08 * notes, "lengths by the law: the usual one %.0f %%, a sixteenth %.0f %%, a half %.0f %%", 100 * len[1] / notes, 100 * len[0] / notes, 100 * len[5] / notes);
    check(home > 0.95 * ends, "%.0f %% of the phrases end on the chord", 100 * home / ends);
    check(top / played > 2.5 * last / played, "tension %.2f at the climax, %.2f at the end", top / played, last / played);
    bool all = true;
    for (int k : kinds) all = all && k > n / 80;
    check(all, "every kind of phrase comes");
    check(apart / back > before + 0.3 && (vary == 0 || least > 0.6), "what comes back is %.2f away from the last time, never under %.2f", apart / back, least);
    before = apart / back;
  }
  for (const float linger : {0.0f, 0.5f, 1.0f}) {
    Solo z;
    z.rng.reseed(5), z.linger = linger, start(z);
    int notes = 0, held = 0, beat = 0, wild = 0;
    for (int k = 0; k < 1500; ++k) {
      const Phrase p = z.take();
      for (int i = 0; i < 32; ++i) step(z, i);
      wild += z.way.kind >= kWild;
      if (z.way.kind < kPause) for (const SoloNote& s : p) ++notes, held += s.len >= 8, beat += s.len >= 8 && s.step % 4 == 0;
    }
    check(held > (0.03 + 0.12 * linger) * notes && beat > 0.8 * held && !wild, linger > 0.7 ? "Linger 1: %.0f %% of the notes last two beats or more, %.0f %% of them from a beat on" : linger > 0 ? "Linger 0.5: %.0f %%, %.0f %%" : "Linger 0: %.0f %%, %.0f %%", 100.0 * held / notes, 100.0 * beat / held);
  }
  for (int u = 0; u < 4; ++u) {
    Solo z;
    z.rng.reseed(4), z.law.usual = 1 << u, start(z);
    int notes = 0, usual = 0;
    for (int k = 0; k < 1500; ++k) {
      const Phrase p = z.take();
      for (int i = 0; i < 32; ++i) step(z, i);
      if (z.way.kind < kPause) for (const SoloNote& s : p) ++notes, usual += s.len == 1 << u;
    }
    check(usual > 0.3 * notes, "Usual note %.0f sixteenths: %.0f %% of the notes composed are that long", 1 << u, 100.0 * usual / notes);
  }
  {  // everything changes: the chords, a third of the way through a phrase
    Solo z;
    z.rng.reseed(9), start(z);
    auto other = [&](int s, int d) { return fits(s, d + 1); };
    int on = 0, late = 0, all = 0;
    for (int k = 0; k < 400; ++k) {
      const bool turned = k % 4 == 3;
      const Phrase p = z.take();
      if (k % 4 == 0 && z.way.kind < kPause) for (const SoloNote& s : p) if (s.step % 4 == 0 || s.len >= 4) ++all, on += other(s.step, s.degree) == 1, late += fits(s.step, s.degree) == 1;
      for (int i = 0; i < 32; ++i) if (turned && i >= 10) z.hear(i & 3, other), z.think(48, 16); else step(z, i);
    }
    check(on > 1.5 * late, "the chords change under it 22 steps before a phrase: %.0f %% of its strong notes are on the new ones, %.0f %% on the old", 100.0 * on / all, 100.0 * late / all);
  }
  {  // the hands
    pajupilli::Rng dice(3);
    auto in = [](int k) { const int c = k % 12; return c == 0 || c == 2 || c == 4 || c == 5 || c == 7 || c == 9 || c == 11; };
    int calm = 0, tense = 0;
    for (int k = 0; k < 400; ++k) {
      const int key = 67 + (k & 1) * 5;
      auto grates = [](const Stop& s) { return s.n == 1 && (s.down[0] <= 2 || s.down[0] == 6 || s.down[0] == 10); };
      calm += grates(stopFor(key, 0.05f, 1, true, 40, in, dice)), tense += grates(stopFor(key, 0.9f, 1, true, 40, in, dice));
    }
    check(calm < 20 && tense > 250, "of 400 double stops %.0f are dissonant at rest, %.0f at full tension", calm, tense);
    const int major[] = {48, 55}, third[] = {64};
    const float at = pullFor(third, 1, major, 2, 0);
    check(at <= -10 && at >= -15, "a major third at rest is tuned %.0f cents from the keyboard's (just: -14)", at);
    check(std::fabs(pullFor(third, 1, major, 2, 1)) >= 20, "and at full tension %.0f", pullFor(third, 1, major, 2, 1));
  }
  return failed ? 1 : 0;
}
