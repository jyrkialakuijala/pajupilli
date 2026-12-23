// The Cuban son's microtiming lanes (Microtiming.md 4.1; the owner, 2026-12-01: a drum part on the grid "feels 'German',
// there is nothing laid back in the beat"): the claves at the centre, the bass early on its anticipations, the bongos,
// maracas and guiro behind, beat 4 (the ponche) together with the bass. Only parts that stand on the grid are moved; a
// part with its player's own timing is kept, but the bass's mean, which is moved as a whole. Two of the hands at least
// have to stand there, each with 16 strokes or more, 85 % of them within 9 ms of a sixteenth.
#pragma once

#include <string>
#include <vector>

namespace pajupilli {

struct SonNote {
  double beat;       // quarters, as written
  double t;          // s
  double len;        // a quarter's length there (s)
  int key, velocity;
  bool drum, bass;   // (neither: the rest of the band, only listened to)
};

struct SonMove { double dt = 0, weight = 1; };  // s, and the velocity's factor

// barBeats: the bar's quarters (4: else nothing). depth: 1 as designed. Empty if nothing stands on the grid.
std::vector<SonMove> planSon(const std::vector<SonNote>& notes, double barBeats, double depth, std::string* said);

}  // namespace pajupilli
