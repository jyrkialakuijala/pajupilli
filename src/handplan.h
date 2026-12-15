// The guitarist's right hand, read beforehand (Strumming.md; research/jazz_guitar.md 13.13): does it hold a pick or is it
// bare, does it strum or do the fingers pluck; and a strumming hand's pattern. The part's notes, their time and
// their dynamics stay the part's: this is how each is touched.
//   - What is in the hand, bar by bar (changed seldom, where there is a rest for it): notes plucked together with a string or more
//     between them (a pinch), a bass sounding on under what comes after: the fingers; quick single lines and strums: the pick. Nylon:
//     always the bare hand; muted, overdriven, distortion: always the pick.
//   - A chord is strummed (five strings or more; four or three where the bars around it strum) or plucked by the fingers together.
//   - The strumming pattern: the pendulum in the smallest note value the part uses (quarters, eighths, sixteenths, triplets): which way each
//     stroke goes follows from its place in the bar; driven chords all down while a hand can. What kind it is
//     (by which swings sound, the meter, the bass notes between): a skank, four to the bar, bass and chord, a
//     waltz, sixteenths, a ballad, the folk and pop strum; each with its own weights (the backbeat, a light up stroke, a push over the
//     bar line), speeds and strings. Two bars alike are not quite alike; the bar before a new four leads into it.
//     Not on the grid: the player's own pendulum, as live.
//   - Ghosts: in sixteenth patterns a swing over an empty place brushes the strings under the left hand, where the
//     chord was let go early enough. The same places, bar after bar.
//   - The thumb: its own force, by what it does: the bass alone (a little more) or beside a bass player (less); in an alternating
//     bass the beats 1 and 3 over 2 and 4. The melody finger a little over the rest.
// A part with its own dynamics gets a third of the pattern's and the thumb's.
// PJ_GUITAR_HANDS (0: before; 2: steel and clean always bare, 3: always the pick), PJ_GUITAR_PATTERN (x the weights), PJ_GUITAR_THUMB (x), PJ_GUITAR_GHOST (x; 0 none),
// PJ_GUITAR_HANDSDEBUG=1 prints the bars.
#pragma once

#include <string>
#include <vector>

#include "riffplan.h"

namespace pajupilli {

struct HandNote { double t, off, beat; int key, vel; };
struct HandStroke {
  double t = 0, last = 0;   // the first and last onset of what comes together (s)
  bool strum = false;       // the hand across the strings (else plucked, or one sweep of the pick)
  bool bare = false;        // the bare hand (else the pick)
  int way = 0;              // +1 down, -1 up (0: the player's choice)
  double weight = 0;        // dB
  double speed = 1;         // x the hand's speed across the strings
  double late = 0;          // s
  int skip = 0;             // so many of the lowest strings left ringing (not struck again)
  double thumb = 0, melody = 0;  // dB
  bool chop = false;        // the stroke's end by the palm (PJ_GUITAR_CHOP): the heel lands on the strings as its keys are let go
  double ahead = 0;         // s its keys come early in -play, for its centre to land on the beat (strumAhead; 0: the first string on it)
  // Flamenco (flamencoPiece()): the stroke a finger's flick out of the hand (rasgueado; 0 none, 1 e, 2 a, 3 m, 4 i, 5 i
  // coming back up, 6 the thumb), and a golpe with it (the ring finger's tap on the top, dB re a mezzo-forte one; -100 none).
  int rasg = 0;
  double golpe = -100;
};
struct HandPlan {
  std::vector<HandStroke> strokes;  // by onset
  std::vector<RiffChuck> ghosts;    // by time
  std::string summary;
};

// notes by onset; band: the other channels' (by onset, not the drums); barBeats: a bar in quarters.
HandPlan planHand(const std::vector<HandNote>& notes, const std::vector<RiffBand>& band, double quarter, double barBeats,
                  const char* instrument);

}  // namespace pajupilli
