// An electric bass's tuning, chosen once per piece for each electric bass part by the director (the owner approved the
// guitars' director-chosen tuning and capo, src/gtrtune.h, 2026-12-03: "auto.wav sounds better than standard.wav"; the basses'
// weakness: "Nothing below E1", weaknesses.md 8: a key under E1 was played an octave up, so a five-string's low B or a drop-D
// line leapt an octave inside a phrase).
//   - The tunings: standard E1 A1 D2 G2; drop D (the E string slackened to D1); the five-string (a low B0 string below the
//     four: another instrument, its own string set). Retuned per piece only, never in a piece.
//   - Physically (src/bassspec.cc bassRetuned()): drop D is the same E string at 0.79 of its tension (T ~ f^2): its
//     inharmonicity B ~ 1 / T up, its internal damping (pi eta f) down with f, its losses above the fundamental kept where
//     they are in frequency, a stroke's swing wider for the same hand (sqrt(T0 / T): the energy the same), so the string
//     stretched by the swing (its tension modulated: Guitar's GuitarSpec::stretch) rises the more in pitch on a hard stroke
//     (as 1 / T^2). The five-string: a .130 string under the E, at its own tension (147 N at 34 in.), core and stiffness,
//     losses, steel under the pickups, height over the frets; the four as on the four-string.
//   - The choice (chooseBassTuning): from the part's notes under E1 and how often they come, and the style. Notes under
//     D1 (C1 .. C#1, B0): the five-string. Only D1 and D#1: drop D when they are rare (or the piece is rock: drop D is its
//     sound), the five-string when they are frequent or the part is modern (pop: the five-string is the session player's bass
//     there; the active slap bass, GM 38). None: standard, nothing changes.
//   PJ_EBASS_TUNING=auto|standard|dropd|five (auto: the director's in -play; -inst plays standard unless it is named).
#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "gtrtune.h"

namespace pajupilli {

struct BassTuning {
  const char* name = "standard";
  int strings = 4;
  int open[5] = {28, 33, 38, 43, 0};  // the open strings' keys, low first
  bool standard() const { return strings == 4 && open[0] == 28; }
  int low() const { return strings - 4; }  // the E string's index (the four-string's 0)
  bool operator==(const BassTuning& o) const { return strings == o.strings && std::equal(open, open + strings, o.open); }
  std::string label() const;  // "standard", "drop D", "five-string (B0)"
};

// The catalogue's tuning of that name (nullptr: none).
const BassTuning* findBassTuning(const char* name);
// What PJ_EBASS_TUNING forces (*forced false: auto, standard returned).
BassTuning forcedBassTuning(bool* forced);

// The planners' tuning (src/bassplan.cc): the part being planned now (src/midifile.cc puts it in force round each electric bass
// part's planning; standard otherwise).
BassTuning& planBassTuning();
struct PlanBassTuning {
  explicit PlanBassTuning(const BassTuning& t) : saved(planBassTuning()) { planBassTuning() = t; }
  ~PlanBassTuning() { planBassTuning() = saved; }
  PlanBassTuning(const PlanBassTuning&) = delete;
  PlanBassTuning& operator=(const PlanBassTuning&) = delete;
  BassTuning saved;
};

struct BassTuneInput {
  const char* inst = "electric-bass";
  std::vector<TuneNote> part;  // the bass part's notes
  bool jazz = false, amped = false, pop = false, latin = false, ballad = false;
};
struct BassTuneChoice {
  BassTuning t;
  int under = 0, d = 0, below = 0;  // notes under D1 a B string reaches (B0 .. C#1), D1 and D#1, under B0 (folded anyway)
  int lowest = 127;
  std::string why, summary;
};
BassTuneChoice chooseBassTuning(const BassTuneInput& in);

}  // namespace pajupilli
