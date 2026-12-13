// A guitar's tuning and capo, chosen once per piece for each guitar part by the director (research/guitar_tuning_capo.md;
// the owner, 2026-12-03: "Director could help to tune a guitar -- or if to use a 'capo' to match the key of the piece (to get
// better open strings and easier slurs)"; and "tuning rules could be spectral -- or could be just heuristics based on the
// style and key / minor/major use of the piece, or emotionality / complexity").
//   - The tunings: standard; half a step down; drop D; drop C# (drop D, half a step down); DADGAD; open G, D, E (slide, blues,
//     folk); and a capo at fret 0-7 on any of them. Retuned per piece only, never in the middle of one.
//   - Physically (retuned()): each string at its new pitch is at a new tension (T ~ f^2), its inharmonicity B ~ 1/T, its losses
//     above the fundamental kept where they are in frequency; a stroke's swing on a slacker string wider for the same hand
//     (GuitarSpec::give: sqrt(T0/T), the energy the same). A capo: every string shorter (the scale from the capo's fret),
//     the fret numbers counted from it, the open strings ending on the capo's padded bar (GuitarSpec::nutLoss) instead of the nut.
//   - The choice (chooseGuitarTuning): heuristics as priors (the style, the key and its mode, the mood, the complexity, the
//     instrument) and the evidence of the notes: the spectral fit of the open strings and their low partials to the whole
//     piece's sounding pitch classes (clashes counted against), and the part's own playing: notes folded under the lowest
//     string, notes on open strings, the hand's reach and shifts, the slurs within a position.
//   PJ_GTR_TUNING=auto|standard|halfdown|dropd|dropcs|dadgad|openg|opend|opene; PJ_GTR_CAPO=auto|0..7;
//   PJ_GTR_RULE=both|spectral|heuristic (which of the two decides; both: the sum).
#pragma once

#include <string>
#include <vector>

#include "guitar.h"

namespace pajupilli {

struct GuitarTuning {
  const char* name = "standard";
  int open[6] = {40, 45, 50, 55, 59, 64};  // the open strings' keys, low first (no capo)
  int capo = 0;                            // the capo's fret (0: none)
  bool standard() const;                   // standard, no capo
  int nut(int s) const { return open[s] + capo; }  // what string s sounds with nothing pressed
  std::string label() const;               // "drop D, capo 2"
  bool operator==(const GuitarTuning& o) const;
};

// The catalogue's tuning of that name (nullptr: none).
const GuitarTuning* findTuning(const char* name);
// The spec with its strings retuned and the capo on (standard: the spec itself, untouched).
GuitarSpec retuned(const GuitarSpec& spec, const GuitarTuning& t);
// What PJ_GTR_TUNING and PJ_GTR_CAPO force (*forced false: both auto, the standard tuning returned).
GuitarTuning forcedTuning(bool* forcedTuning, bool* forcedCapo);

// The planners' tuning (src/jazzplan.cc, src/riffplan.cc, src/guitarfit.cc): the part being planned now (src/midifile.cc puts it
// in force round each part's planning; standard otherwise). kOpen[s] in those files reads it.
GuitarTuning& planTuning();
struct PlanTuning {
  explicit PlanTuning(const GuitarTuning& t) : saved(planTuning()) { planTuning() = t; }
  ~PlanTuning() { planTuning() = saved; }
  PlanTuning(const PlanTuning&) = delete;
  PlanTuning& operator=(const PlanTuning&) = delete;
  GuitarTuning saved;
};
struct OpenStrings {
  int operator[](int s) const { return planTuning().nut(s); }
};

// The piece and the part, as the choice needs them.
struct TuneNote { double t, off; int key, vel; };
struct TuneInput {
  const char* inst = "steel-guitar";
  std::vector<TuneNote> part;   // the guitar part's notes
  std::vector<TuneNote> all;    // every pitched note of the piece (not the drums)
  int tonic = -1;               // the key (0 C .. 11 B; -1: not known)
  bool minor = false;
  double quarter = 0.5;         // s (the median)
  bool jazz = false, amped = false, pop = false, latin = false, stringBand = false, bluegrass = false, ballad = false;
  bool riff = false;            // the part read as a riff (src/riffplan.h)
  int frets = 20;
};
struct TuneScore {
  GuitarTuning t;
  double total = 0, prior = 0, spectral = 0, play = 0;  // (lower is better: costs)
  double openShare = 0, foldShare = 0, slurShare = 0;
  std::string why;              // the main reasons
};
struct TuneChoice {
  GuitarTuning t;               // the one played
  TuneScore chosen, standard;   // its score and standard's
  GuitarTuning spectral, heuristic;  // what each rule alone would choose
  std::string rule;             // "both", "spectral", "heuristic", or "PJ_GTR_TUNING" when forced
  std::string summary;          // to print
};
TuneChoice chooseGuitarTuning(const TuneInput& in);

}  // namespace pajupilli
