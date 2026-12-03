// A trumpeter's breaths (Breathing.md 10): where in a line the air is taken, how long before the
// next note, how deep. All of a line's breaths are chosen together, over the state of the lungs:
// the cheapest way through it, where a breath costs by how badly it fits its place (a phrase's end,
// a long note, a leap: well; a sigh, a run, a climb: ill) and by what it takes of the note before,
// and the lungs cost by being near empty, or fuller than 80 % (the back-pressure shuts the throat).
//   - In tempo: the breath takes the last subdivision before the next note, and ends at it: no
//     holding. Its length bounds how much it takes in (corners of the mouth: ~5 l/s).
//   - The depth is what the phrase to come needs.
//   - Through the nose only in a long rest before something quiet.
#pragma once

#include <vector>

namespace pajupilli {

struct AirNote {
  double on, off;                  // s
  int key, vel;
  double quarter = 0.5;            // s, here
  bool last = false;               // a phrase's last
  bool bound = false;              // leaned into the next (a sigh): no breath after it
};
struct AirBreath {                 // before a note (the one of the same index)
  double secs = 0;                 // how long (0: none taken)
  double depth = 0;                // the lungs after it, 0 .. 1
  double litres = 0;               // taken in
  bool nose = false;
};
struct AirPlan {
  std::vector<AirBreath> before;   // per note
  std::vector<double> off;         // per note: where it stops (s; its own off, or earlier for the breath)
  std::vector<double> fill;        // per note: the lungs at its start
  int taken = 0, cut = 0, noses = 0;
  double least = 1, most = 0;      // the lungs' lowest, the deepest breath
};
// A monophonic line, sorted. played: its lengths are a player's own (a note gives up less gladly).
// flowScale: the air the instrument's tone takes, x the trumpet's at the same key and velocity (the trombone, the
// tuba, the horn: their players breathe by the same rules on their own air).
AirPlan planTrumpetAir(const std::vector<AirNote>& line, bool played, double flowScale = 1);

// The chest's own pressure at a fill (kPa; Breathing.md 4.1).
double chestPressure(double fill);

}  // namespace pajupilli
