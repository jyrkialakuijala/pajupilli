// A voice that gives way to a new note fades over 10 ms (Note::steal, 1 -> 0) instead of stopping
// dead, which clicked: the oldest released note gives way, else the oldest; a note already fading
// is not counted. Past kMax + 8 notes the oldest fading one goes at once. (The effects' keyboards:
// rain, soundtrack, atmosphere, brightness, goblins, echoes.)
#pragma once
#include <algorithm>
#include <vector>

template <class Note>
void stealVoice(std::vector<Note>& notes, int kMax) {
  int live = 0;
  for (const Note& n : notes) live += n.steal < 0;
  if (live >= kMax) {
    auto it = std::find_if(notes.begin(), notes.end(), [](const Note& n) { return n.steal < 0 && !n.down; });
    if (it == notes.end()) it = std::find_if(notes.begin(), notes.end(), [](const Note& n) { return n.steal < 0; });
    if (it != notes.end()) it->steal = 1, it->down = false;
  }
  if (int(notes.size()) >= kMax + 8) {
    auto it = std::find_if(notes.begin(), notes.end(), [](const Note& n) { return n.steal >= 0; });
    notes.erase(it != notes.end() ? it : notes.begin());
  }
}

// The fade's step per sample (10 ms), and its gain: a smoothstep, no corner at either end (a
// straight fade's corners still clicked on a tuning fork's pure tone).
inline double stealStep(double fs) { return 1 / (0.01 * fs); }
inline double stealGain(double s) { return s * s * (3 - 2 * s); }
