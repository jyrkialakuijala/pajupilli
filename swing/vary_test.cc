// Ten thousand choruses of vary.h against its rules. g++ -O2 -std=c++17 vary_test.cc -o build/vary_test && build/vary_test
#include <cmath>
#include <cstdio>
#include <set>

#include "vary.h"

int main() {
  using namespace swing;
  const std::vector<Note> tune = chorus();
  pajupilli::Rng die(1);
  long wrong = 0, notes = 0, changed = 0;
  std::set<std::vector<double>> seen;
  int k = 0;
  const auto check = [&](bool ok, const char* what, const Note& n) { if (!ok && ++wrong < 20) std::printf("BAD %s at %.2f key %d, chorus %d\n", what, n.at, n.key, k); };
  for (; k < 10000; ++k) {
    const bool again = k & 1;
    const std::vector<Note> line = varied(tune, again, [&](double at) { return k % 3 || (int((at + 2) / 16) & 1); }, die);
    std::vector<double> print;
    int breaths = 0, before = 0;
    for (const Note& n : tune) before += n.first;
    for (size_t i = 0; i < line.size(); ++i) {
      const Note& n = line[i];
      ++notes, breaths += n.first, print.push_back(n.at), print.push_back(n.key);
      check(n.len >= 0.5 && n.at >= 0, "length", n);
      check(n.key >= 70 && n.key <= 83, "range", n);
      if (i > 0) check(line[i - 1].at + line[i - 1].len <= n.at + 1e-6, "overlap", n), check(n.first == (n.at > line[i - 1].at + line[i - 1].len + 0.1), "breath", n);
      if (!again && n.at < 32) check(i < tune.size() && tune[i].at == n.at && tune[i].key == n.key && (tune[i].len == n.len || n.at == 31.5), "plain first", n);
      if (k % 3 == 0 && !(int((n.at + 2) / 16) & 1)) { bool same = false; for (const Note& t : tune) same |= t.at == n.at && t.key == n.key; check(same, "someone else's", n); }
      const double beat = std::fmod(n.at, 32);
      if (beat >= 30) { bool same = false; for (const Note& t : tune) same |= t.at == n.at && t.key == n.key && (t.len == n.len || beat == 31.5); check(same, "pickup", n); }
      bool same = false;
      for (const Note& t : tune) same |= t.at == n.at && t.key == n.key;
      changed += !same;
    }
    check(breaths == before, "breaths", line[0]);
    bool same = line.size() == tune.size();
    for (size_t i = 0; same && i < line.size(); ++i) same = line[i].at == tune[i].at && line[i].len == tune[i].len;
    check(!same, "nothing varied", line[0]);
    seen.insert(print);
  }
  std::printf("%ld notes, %.0f %% not where or what the tune has, %zu different choruses, %ld wrong\n", notes, 100.0 * double(changed) / double(notes), seen.size(), wrong);
  return wrong > 0;
}
