// What the drummer holds, brushes or sticks, through the piece: the director decides beforehand (the owner, 2026-12-01: "director could decide where
// brushes and where sticks"; "they may need to interact with differential equations defining the drama in the pieces since they will be style
// borders/transitions"). research/brush_stick_director.md. Time in bars, all of it known to its end.
//
//   - The evidence E (-1 brushes .. 1 sticks): the ride 2.5 strokes a bar or more (four bars, one back and two ahead): 1; the snare 2.5 or more and the ride
//     under 2: -1; else 0.
//   - The drama x, drawn to D (the pocket's drive where there is one, else the band's level, over its median, and its rise: four bars ahead over the
//     four before), slowly up (3 bars) and quickly down (1.5):   dx/dt = (D - x) / tau.
//   - A border is where the past and the future disagree (Director.md I.2): dm/dt = (p - m) / 4 bars run from both ends over the picture p (the ride, the
//     snare, the band's level, its notes, the bass's); n = |m_past - m_future|, over the piece's usual largest: 0 .. 1.
//   - What is in the hands, s (-1 .. 1), has two wells with a wall between, and stays where it is until pushed over it. A border lowers the wall:
//         ds/dt = ((1 - 0.8 n) (s - s^3) + g (E - Em) + b Em + h x + kick) / tau
//     Em the piece's mean E, b Em its usual side: a piece that plays alike all through is moved only by a strong x at a strong border (rarely: the
//     owner; never in a ballad). A written change of kit kicks for two bars. The crossings are the swaps, moved to the bar of the change, crash or
//     border near; eight bars at the least between them, two of the director's own.
// Printed (PJ_DRUM_HANDS 1; 2: each bar); it moves no sound yet.
#pragma once

#include <string>
#include <vector>

namespace pajupilli {

struct ImplBar {
  double ride = 0, snare = 0, crash = 0;   // strokes
  double level = -1, onsets = 0, bass = 0; // the pitched parts' mean velocity (-1: none), their onsets, the bass's
  double drive = 0;                        // (the pocket's u)
  int kit = -1;                            // a change of kit in this bar: 1 to brushes, 0 from them (-1: none)
};
struct ImplBorder {
  int bar = 0;
  bool sticks = false;     // what is taken up
  char why = 's';          // 'k' written (a change of kit), 's' what the drummer plays, 'd' the director's own
  double drama = 0, novelty = 0;
};
struct ImplPlan {
  bool any = false, startSticks = false;
  std::vector<ImplBorder> borders;
  std::vector<double> drama, novelty, state, evidence;  // by bar
};
struct ImplSetup {
  bool ballad = false, haveDrive = false, brushKit = false;  // (brushKit: at the beginning)
};
ImplPlan planImplements(const std::vector<ImplBar>& bars, const ImplSetup& setup, std::string* summary);

}  // namespace pajupilli
