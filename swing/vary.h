// The tune as one who has it alone says it: plainly the first time, and a little otherwise each time it comes back. Four ways, all of them a singer's:
//   late   the note comes half a beat after its beat, and the one before it is held till then
//   early  it leans in over the barline, half a beat ahead
//   twice  it is said again, as two syllables
//   turn   a long note goes a step up and back again
// What is done to a figure is done to it again where the figure returns: it is meant. The phrases, their breaths and the pickups stay.
#pragma once

#include <algorithm>
#include <vector>

#include "../src/rng.h"
#include "solo.h"

namespace swing {

enum Way { kLateIn, kEarly, kTwice, kTurn, kWays };

// Whether the note that begins at this beat could be said so; if so, it is.
inline bool said(std::vector<Note>& line, double at, Way way) {
  const auto it = std::find_if(line.begin(), line.end(), [&](const Note& n) { return n.at == at; });
  if (it == line.end() || it->len < 1.5) return false;
  const size_t i = size_t(it - line.begin());
  Note& n = line[i];
  Note* before = i > 0 && !n.first ? &line[i - 1] : nullptr;
  if (way == kLateIn) {
    if (before) before->len += 0.5;
    n.at += 0.5, n.len -= 0.5;
  } else if (way == kEarly) {
    if (!before || before->at + before->len > at - 0.5 + 1e-6) {
      if (!before || before->len < 1) return false;
      before->len = at - 0.5 - before->at;
    }
    n.at -= 0.5, n.len += 0.5;
  } else if (way == kTwice) {
    const Note again{at + 0.5, n.len - 0.5, n.key, false};
    n.len = 0.5, line.insert(line.begin() + long(i) + 1, again);
  } else {
    const double first = n.len >= 2.5 ? 1.5 : 0.5;
    int up = n.key + 1;
    while (!improvised::inScale(up, chordAt(at + first))) ++up;
    const Note over{at + first, 0.5, up, false}, back{at + first + 0.5, n.len - first - 0.5, n.key, false};
    n.len = first, line.insert(line.begin() + long(i) + 1, {over, back});
  }
  return true;
}

// again: the tune has been heard before this chorus. mine(beat): whether the one who varies it has it there; the rest stays as written.
template <class Mine> std::vector<Note> varied(const std::vector<Note>& tune, bool again, const Mine& mine, pajupilli::Rng& die) {
  std::vector<Note> line = tune;
  // (each eight's returning figure, and the notes after them that the lines go to)
  static const std::vector<double> kFigure[2] = {{0, 8}, {16, 24}}, kGoal[2] = {{12, 20, 24, 4}, {4, 8, 12}};
  static constexpr int kGoals[4] = {0, 1, 1, 2};
  for (int e = 0; e < 4; ++e) {
    const int figure = int(4 * die.unit()), other = 1 + int(3 * die.unit()), from = int(die.unit() * 4);
    if (e == 0 && !again) continue;
    const bool bridge = e == 2;
    // (a figure begins its phrase: nothing to lean in over)
    const Way way = figure == kEarly ? kTurn : Way(figure);
    for (double at : kFigure[bridge]) if (mine(32 * e + at)) said(line, 32 * e + at, way);
    int left = kGoals[e] + (again && e > 0);
    const auto& goals = kGoal[bridge];
    for (size_t k = 0; k < goals.size() && left > 0; ++k) {
      const double at = 32 * e + goals[(k + size_t(from)) % goals.size()];
      if (!mine(at)) continue;
      for (int w = 0; w < kWays; ++w)
        if (const Way next = Way((figure + other + w) % kWays); next != way && said(line, at, next)) { --left; break; }
    }
  }
  return line;
}

}  // namespace swing
