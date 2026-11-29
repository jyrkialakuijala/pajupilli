// The jazz drummer's ride and hi-hat, and the swing of a straight-written jazz file (Hihat.md).
//
// The owner (2026-11-28): the ride and the hi-hat were "like bureaucrat playing": every stroke at
// the file's velocity and time. Most General MIDI jazz files give a flat ride (one velocity), often
// quantized and sometimes not even swung. Before the song the drummer reads the ride and hi-hat
// part and plays it (planRide):
//   - the default way, "slight accent on 2 and 4" (the owner): 2 and 4 1 dB over 1 and 3, the
//     skip (the swung off-beat) 6 dB under 1 and 3;
//   - the level follows the band (the pitched parts' velocities over the last bar), up to ±4 dB;
//   - the form: the first beat of every 4 bars +1 dB, of every 8 +1.5; the bar before the 8
//     growing into it;
//   - variation (a flat file only): the skip before 1 or 3 left out in one bar of ten, each
//     stroke ±1 dB (the hand), and its time a little off a quantized grid (2 and 4 tighter: sd
//     3 ms, the rest 6 ms; Hofmann et al. 2017);
//   - the hi-hat's foot on 2 and 4 12 ms ahead of the ride (Hofmann et al. 2017: 9-28 ms), and
//     following the band as the ride does; a stick on the closed hi-hat accented as the ride is.
// A played-in file (its ride's velocities varied) keeps its own accents and times; the drummer
// adds half the band's following and, if its four beats are even, the slight lean on 2 and 4.
// PJ_RIDE_PLAN=0: the file's strokes as they are.
//
// The swing (src/midifile.cc): "all straight written jazz should swung, particularly drums and bass
// together" (the owner). The drummer's ratio by the tempo (drummerSwing: a logistic curve, the owner's), the drums and the bass at it, the other parts at a softer one (soloists swing less).
#pragma once

#include <string>
#include <vector>

#include "drumkit.h"

namespace pajupilli {

// The drummer's swing: the long note against the short in a swung beat, at `bpm` quarters a
// minute, on a logistic curve (the owner's model): 1 + 1.6 / (1 + exp(0.025 (bpm - 175))): 2.4 at
// 100, 2.1 at 145, 1.8 at 175, 1.2 at 250, 1.1 at 300; the short note never under 100 ms. PJ_SWING
// scales (ratio - 1); PJ_SWING_TOP, _MID, _STEEP the curve.
double drummerSwing(double bpm);
// The other parts' (soloists, horns, the piano: straighter): the same curve topped at 2.0 with its
// middle at 130 bpm: 1.6 at 120, 1.4 at 145, 1.1 at 210.
double partSwing(double bpm);
// A part's swing by its program and key (the owner's profiles, 2026-11-28):
//   - the keyboards by hand, blended across a split key: the low hand (comping) on the drummer's
//     curve topped at its own ceiling, the high (melody) straighter, topped lower with its middle at
//     155 bpm: piano 2.40 / 1.75 split at C4, drawbar organ 2.50 / 1.60 at 58 (the sharpest),
//     vibraphone 2.30 / 1.70 at 62, celesta 2.00 / 1.45 at 60. At 130 bpm a piano's comping
//     ~2.0, its right hand ~1.5;
//   - the horns (programs 56-79) straightest: topped at 1.7 (1.35 at 130 bpm), and laid back a
//     little (src/midifile.cc, PJ_SWING_LAYBACK_MS);
//   - the rest (guitars, strings, voices): partSwing.
double instrumentSwing(double bpm, int program, int key);
// Where the beat's point p (0 .. 1) goes when the beat is swung at ratio r: the half to r / (1 + r),
// the beat's two halves stretched and squeezed (a note-off with its note).
double swingWarp(double p, double r);

// The band's groove, phrase by phrase (8 bars; the owner, 2026-11-28, Hihat.md 3.4): the weight
// on 1 and 3 or on 2 and 4 and the swing with it, changed only at a phrase's start.
//   - grounded ('g'): 1 and 3 (lean -0.6: 1 and 3 0.6 dB over 2 and 4), straighter (the swing's
//     (ratio - 1) x 0.5). Where the bass plays a two-feel (up to 2.6 notes a bar, under its
//     own usual), where the lines are dense (a quarter of the beats with runs, twice the usual), a quiet first phrase (the
//     intro, the head's start), and a quiet phrase after a shout (the band exhaling);
//   - the pocket ('p'): 2 and 4 (lean 1), the swing as it is; the weight growing with the band's
//     level (lean 0.5 .. 1.5: a solo building);
//   - shout ('s'): hard 2 and 4 (lean 2), wider by its loudness (the swing follows the band's
//     level, src/midifile.cc). The loudest quarter of the phrases, 6
//     velocity over the median, not the first.
// The hi-hat's foot with it (a shout's 1 dB up, grounded's 1.6 down). PJ_GROOVES=0: the pocket
// throughout.
struct GroovePhrase {
  double level = -1;      // the pitched parts' mean velocity (-1: none)
  double bassPerBar = 0;  // the bass's notes a bar
  double runShare = 0;    // the beats with sixteenth runs (0 .. 1)
};
struct Groove {
  double lean = 1, swing = 1;
  char kind = 'p';
};
std::vector<Groove> planGrooves(const std::vector<GroovePhrase>& phrases, std::string* summary);

// The director's swing course (the owner, 2026-11-28: "the director needs [to] work out the
// swung ratio using the differential equation for designing the performance in the beginning").
// Before the song, beat by beat, the swing's depth x (the factor on the ratio's swing, ratio - 1)
// follows its target T (the groove, the dynamics, the straight passages):
//     dx/dt = (T - x) / tau,
// asymmetric and causal (the owner: not a Gaussian, which is symmetric and smears a sudden change
// before it happens): flattening fast, tau 60 ms (into a straight passage, a subito piano: the
// band snaps together), deepening slowly, tau 300 ms (back into the pocket over a beat or two)
// (PJ_SWING_TAU_FLAT, PJ_SWING_TAU_SWING). `beatSec`: each beat's length. Returns x at each beat's
// start (held through the beat, so a note and its end move alike).
std::vector<double> swingCourse(const std::vector<double>& target, const std::vector<double>& beatSec);

struct RideStroke {
  int velocity = 0;
  double dt = 0;      // s, the time moved
  bool drop = false;  // not played
};

// For every drum-channel note on the ride (51, 59, 53) and the hi-hat (42, 44, 46) among `notes`, in
// their order: how it is played. `notes`: the song's note-ons in time order; `beatsPerBar`: the
// meter's quarters; `quantized`: the drums lie on a grid (their time may be loosened);
// `grooves`: a phrase's (8 bars') groove (planGrooves; empty: the pocket); `summary`: what the
// drummer read and chose.
std::vector<RideStroke> planRide(const std::vector<DrumPlanNote>& notes, const std::vector<DrumTempo>& tempo,
                                 double beatsPerBar, bool quantized, const std::vector<Groove>& grooves,
                                 std::string* summary);

}  // namespace pajupilli
