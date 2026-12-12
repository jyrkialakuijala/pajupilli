// A file's note an instrument cannot play as written (weaknesses.md 2.3), one rule for all: each
// instrument keeps its own way with it (not played, folded by octaves into its compass, played at
// its edge key), and -play says so once per part at the end of the render, e.g.
//   (organ-plan 1: of 250 notes: 89 under its compass, C2, not played)
//   (nylon-guitar 3: of 300 notes: 12 under its compass, E2 (from C2), folded up by octaves; 2 over it, B5 (to D6), folded down by octaves)
// Nothing is said when every note was played as written. The places that move or drop a note
// call compassNote(); the part being played is the one in scope (CompassScope: an ensemble's
// keys, an organ's or a tonewheel's manuals from -play); outside one (-inst, live) nothing is kept.
#pragma once

#include <string>

namespace pajupilli {

enum class Compass { kSilent, kFolded, kClamped };

struct CompassTally {
  static constexpr int kKinds = 3;
  int under[kKinds] = {}, over[kKinds] = {};  // notes, under the compass and over it
  int lo[kKinds] = {}, hi[kKinds] = {};        // the compass's edges (the last told)
  int lowest[kKinds] = {128, 128, 128}, highest[kKinds] = {-1, -1, -1};  // the farthest keys the file asked beyond them
  // Keys a note was moved to, not yet taken up by its player: how it was counted (0: not moved;
  // +-(kind + 1): under, over), so a second move is the same note's.
  signed char moved[128] = {};
  // A chord's notes its players could not play as written (src/director.h planBowedChords; a few
  // players dividing more notes than they are): moved by an octave, not played.
  int chordMoved = 0, chordDropped = 0;
  bool any() const;
  // "of 250 notes: 89 under its compass, C2, not played; 3 over it, C7, not played" ("": none)
  std::string say(int notes) const;
};

// A key the instrument could not play as written (key: the file's; lo, hi: its compass there; to:
// the key it was moved to, which its player may move again: one note, counted once, the player's
// compass said).
void compassNote(Compass what, int key, int lo, int hi, int to = -1);
// A key passed on as written (a later move of it is the file's note's own).
void compassPlain(int key);
// A chord's note moved by an octave (moved) or not played: to the tally in scope.
void compassChord(bool moved, int n = 1);

// The tally notes go to while it is alive (nested scopes: the innermost).
class CompassScope {
 public:
  explicit CompassScope(CompassTally* t);
  ~CompassScope();
  CompassScope(const CompassScope&) = delete;
  CompassScope& operator=(const CompassScope&) = delete;

 private:
  CompassTally* prev_;
};

}  // namespace pajupilli
