// Is the piece pop? The director's verdict that turns the pop mode on (PopDrums.md 8a): a score
// from the band and the drum part, counted on the file before anything plays. A starting point
// (the owner, 2026-11-29: "I don't care if it fails, we just need a starting point"): the cues
// and their weights are those that told the collection's pop files from its rock, jazz and
// classical ones; the steady-beat test is a crude one of its own.
//   PJ_POP_MODE (1): 0 never, 1 by the rule, 2 always (a file with drums).
//   PJ_POP_SCORE (3): the score from which a piece is pop.
// What the mode does so far: a piano and an upright (or fretless) bass in a pop piece are not a
// jazz group (sticks, not brushes; no jazz manners from that test), and popPiece() tells the
// players. The pop drum set and its player are to come (PopDrums.md 9).
#pragma once

#include <string>

namespace pajupilli {

struct PopInput {
  int notes[128] = {};   // the melodic channels' note-ons by General MIDI program (0 ..)
  int drums[128] = {};   // the drum channel's strokes by key
  int kit = 0;           // the drum channel's program (its most used)
  int parts = 0;         // melodic channels with notes
  double beats = 0;      // the drum part's length in quarter notes
  double swung = 0;      // of the hi-hat's and ride's off-beat strokes, the share on the triplet's thirds
  double sixteenths = 0; // of the hi-hat's and ride's strokes, the share on the "e" and the "a"
  double fourFloor = 0;  // of the bars with a bass drum on a beat, the share with it on all four
};
struct PopVerdict {
  bool pop = false;
  bool beat = false;     // a drum part with a steady beat's makings (the rule's condition)
  int score = 0;
  std::string why;       // the cues that counted, to print
};
PopVerdict popVerdict(const PopInput& in);
// The piece playing (-play): pop by the verdict. Before a file is read: no.
bool& popPiece();

}  // namespace pajupilli
