// The hand on a lead-bass synth's knobs (research/clock_fusion.md 2): gently turned through a song, to vary the
// sound and to build tension, each move with a reason in the music.
//   - Into a section that grows (two bars' onsets 1.5 x the two before): over the bars before it, up to
//     eight, the cutoff opens and, from half-way, the emphasis, the detune and the mixer's drive come up; at
//     the arrival the emphasis and detune let go within a beat and the filter stays a little open, easing
//     back over eight bars.
//   - Into one that thins: the last two bars close, opening again over four.
//   - Between: every four bars the filter leans with the part (its next four bars higher or denser than
//     the last four: open a little; lower or sparser: close); a part that does the same keeps it still.
//   - The last four bars close.
// The colour moves, not the loudness (the owner: "shouldn't get louder"): each setting is probed on the
// instrument (LeadPlayer::setRide) and its level made up.
// One hand: the moves are slow (smooth from rest to rest), nothing under a beat. A channel riding the filter
// itself (CC 71, 74) is left alone. PJ_KNOBRIDE scales it (0: none).
#pragma once

#include <string>
#include <vector>

namespace pajupilli {

struct RideNote { double t, beat; int key; };  // the part's notes, by onset
struct RideKnobs { double cutoff = 0, res = 0, detune = 1, drive = 1, gainDb = 0; };  // semitones, the resonance knob's units, x, x; what keeps it as loud
struct KnobRide {
  struct Point { double t; RideKnobs k; };
  std::vector<Point> points;  // by time; smooth between
  std::vector<int> probe;     // keys the part plays (low, middle, high) and how hard, for the level
  int probeVel = 96;
  std::string summary;
  RideKnobs at(double t) const;
};

// fullness: each bar's onsets in the whole band; barTime: each bar's start (s), one more than the bars.
KnobRide planKnobRide(const std::vector<RideNote>& part, const std::vector<double>& fullness, const std::vector<double>& barTime, double barBeats);

}  // namespace pajupilli
