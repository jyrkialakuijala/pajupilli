// A string player's bowing, planned (Phrasing.md 3.1 item 4, VolumeLines.md 3.5): which way each stroke goes, as a
// player marks a part before playing it, instead of each new stroke turning the other way from the last.
//   - A stroke is a note and the notes slurred to it (the director's joins, src/joins.h).
//   - The down-bow (from the frog: the arm's weight) for a strong beat, the up-bow (from the tip, gathering) for an
//     upbeat: each stroke leans by the place in the bar where it begins (the downbeat +0.5, the half bar +0.1, a
//     beat -0.15, off the beat -0.4, -0.5).
//   - The up-bow into a growth: a stroke that grows through it (its level at the end over its start by 0.03 or more,
//     or it leads up to the next one) leans up by 1 at most; one that falls away (a diminuendo, a phrase's tapering
//     last stroke) leans down by 0.6 at most.
//   - Strokes go in turn; two the same way (a retake: the bow lifted and set again at the frog or the tip) cost 0.3
//     where the gap before gives the time (0.15 s or more), 2.5 where it does not (a hooked stroke).
//   - The best path through the part's strokes (Viterbi): the strongest leanings win, the rest follow in turn.
#pragma once

#include <vector>

namespace pajupilli {

struct BowStroke {
  double weight = 0;  // the place where it begins: 1 the downbeat, 0.6 the half bar, 0.35 a beat, 0.1 half a beat, 0
  double gap = 1;     // s from the stroke before's end (a rest: long)
  double grow = 0;    // its level's change through it, -1 .. 1 (+: a crescendo into its end, or leading up)
  bool taper = false; // a phrase's last stroke, tapering
};

struct BowingStats { int strokes = 0, retakes = 0, down = 0, againstBeat = 0; };

// Per stroke +1 down-bow, -1 up-bow.
std::vector<int> planBowing(const std::vector<BowStroke>& strokes, BowingStats* st = nullptr);

}  // namespace pajupilli
