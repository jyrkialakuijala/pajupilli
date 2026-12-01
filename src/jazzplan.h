// The jazz guitarist's reading of a part before playing it (GM 27; research/jazz_guitar.md 13): what
// makes a line vocal is decided by the phrase, the fingering and what was said before, none of which
// can be known at a key. In a player's order of importance: time, tone, ideas, notes. So the plan is
// mostly touch and joins; it adds few notes, and none to a part a human played.
//   - Phrases: cut at rests and long notes; a phrase alike an earlier one (its rhythm and intervals)
//     is a restatement: the second time said more inwardly (softer, towards the neck), the third
//     firmer and joined differently, then something new. The first two are articulated alike.
//   - The fingering: the whole phrase's strings chosen together (the least motion of the hand, steps
//     kept on one string where a slur wants them). On a guitar a legato is something done, and only
//     where the fingers allow it: the plan makes the places.
//   - Slurs: hammer-ons and pull-offs from the off-beat into the beat, the pair's first picked;
//     never three in a row, never into an accent; pull-offs a little more than hammer-ons; more when fast.
//   - Slides: a step into a longer note, or a move of the hand, glided on the string; a scoop from a
//     fret (two) below into a phrase's first or longest note; a rare fall off a phrase's end.
//   - Swallowed notes: the off-beat note lower than both its neighbours, or one a human played far
//     under them.
//   - Dynamics: accents where the line turns, at its top, more on off-beats; the phrase's arc. A part
//     all of one velocity gets all of it; one whose velocities vary has said it (none: never twice; PJ_JAZZ_DOUBLE 1: as before). A part played hard throughout is
//     picked softer into more gain (PJ_JAZZ_LIGHT): the touch's room kept for its accents.
//   - Space: a phrase run straight into the next ends a breath early.
//   - Vibrato on long notes, late, less on the chord's root and fifth; a blue note curled up a little.
//   - A held comping chord now and then slid into from a fret below.
// For a part on the grid, also: a phrase's start laid back and caught up by its top; a restatement's first note anticipated
// by a swung off-beat; a third statement in octaves (the thumb's); an enclosure, a chromatic
// pickup or a trill where there is room. Arrivals stay where they were: a glide starts early.
// The time (a part on the grid; PJ_JAZZ_TIME, 0: as before): against the ride where there are drums, else the bass.
//   - four to the bar: with the ride or up to 10 ms ahead, with the hi-hat's foot on 2 and 4; never over
//     7 ms ahead of the bass as heard (its pluck comes 10-20 ms before it is heard: the guitar falls into its bloom);
//   - comping: 10-25 ms behind, more when the band is calm, 4 more off the beat (at the drummer's swing); a short
//     stab on 2 or 4 with the foot's chick; low chords near the bass, and short; a bass in two: 5 more on 2 and 4; no drums:
//     tight with the bass on 1 and 3, dead strokes now and then on 2 and 4;
//     not on top of the snare's accents but after them;
//   - over a bass (PJ_JAZZ_ROOTLESS): a low root the bass plays left out of a chord of four notes or more (three are left; under D3);
//   - calm and soft: the chords by the fingers, all notes at once (PJ_JAZZ_FLESH), steady through four bars;
//   - the line: behind on the beats (up to 35 ms) at a phrase's start, its off-beats with the ride's skip; a quick run up to 15 ms ahead
//     when the band drives; a low line a little after the bass.
// PJ_JAZZ_PLAN: 0 none (the player as live), 1 in a jazz piece, 2 always. PJ_JAZZ_SLUR, _SLIDE, _GHOST, _DYN, _BREATH,
// _VIB, _CURL, _CHORDSLIDE, _LAY, _ORN scale each (0: none); PJ_JAZZ_WAY (the pick in quick runs: the louder of every other note down, else the beat); PJ_JAZZ_PLANDEBUG=1.
#pragma once

#include <string>
#include <vector>

#include "freeplan.h"
#include "riffplan.h"

namespace pajupilli {

struct JazzNote { double t, off, beat, offBeat; int key, vel; double lag = 0; };  // the part's notes (s; quarters as written; lag: how far
                                                                                  // behind it the drummer's own swing would put it, s)
// What the guitarist's time leans on (Pocket.md 1.9): the pocket's course by the beat (the ride's and the bass's offsets as heard, s, late
// positive; the drive; how free, 0 together), the drums' and the bass's strokes as they will come.
struct JazzTime {
  struct Hit { double t, beat; int key, vel; };
  std::vector<double> ride, bass, drive, free;
  std::vector<Hit> drums, basses;
  double scale = 1;  // (a Latin piece's 0.3)
};
struct JazzStroke {
  enum How { kPick, kSlur, kSlide, kScoop, kTrill, kGhost };
  double t = 0;              // the onset (s, as it will come: after the plan's moves)
  int key = 0;
  How how = kPick;
  int string = -1, fret = 0; // where (-1: the player's choice)
  double vel = 1;            // x its velocity
  double from = 0, secs = 0; // a slide's or scoop's start (semitones from the note), its length
  bool joins = false;        // the string sounds on past its key into the next stroke (a slur's, a slide's)
  double cut = 0;            // let go so many s after the onset (0: as the key says)
  double fall = 0;           // at the end: off down so many semitones
  double vib = 0, vibIn = 0.35;  // the vibrato's depth (cents), when it begins (s)
  double curl = 0;           // cents
  double place = 0;          // the hand along the string: -1 neck .. 1 bridge
  bool even = false;         // a slide that keeps its swing (a half step pressed on: as loud as the note picked)
  int way = 0;               // the pick: 1 down, -1 up (0: the player's choice)
  bool soft = false;         // a swallowed note the file's velocity already plays under its neighbours: not softened again
  bool flesh = false;        // a chord plucked by the fingers, all its notes at once
};
struct JazzMove { double t; int key; double dt, len = 0; };       // an onset (as in the file) moved; its length at most len s (0: as written)
struct JazzDrop { double t; int key; };                           // a note left out (the bass has it)
struct JazzAdd { double t, off; int key, vel; };                  // a note put in
// Whose reading it is: how much of each thing (x the knobs). The others' (lineManner(), research/jazz_guitar.md 13.12): the joins and the
// pick's way alone, of real lines only (no note sounding on over the next two: an arpeggio is not a line); the time, the dynamics,
// the notes stay the part's. lowest: no joins under it (a driven guitar's chugs).
struct JazzManner {
  double slur = 1, slide = 1, scoop = 1, half = 1, gliss = 1;
  double ghost = 1, dyn = 1, breath = 1, vib = 1, curl = 1, chord = 1, fall = 1, lay = 1, time = 1, orn = 1, root = 1, flesh = 1, light = 1;
  bool lines = false, heldPicked = false;  // (heldPicked: a held, leaned-on note is not joined to)
  int lowest = 0;
  FreePlan free;  // (the director's: where it is picked plainly, no joins, scoops or glided runs)
};
JazzManner lineManner(const char* instrument);  // (PJ_GUITAR_JOINS scales; slur 0 and slide 0: none)
struct JazzPlan {
  bool on = false, grid = false;
  double light = 1, lightBy = 0;    // x every velocity, given back as gain (the median's fall)
  std::vector<JazzStroke> strokes;  // by onset
  std::vector<JazzMove> moves;
  std::vector<JazzDrop> drops;
  std::vector<JazzAdd> adds;
  std::string summary;
};

// notes by onset; band: the other channels' (by onset); tonic: the key (-1: not known).
JazzPlan planJazzGuitar(const std::vector<JazzNote>& notes, const std::vector<RiffBand>& band, double quarter, double barBeats,
                        int tonic, bool jazz, int frets, const JazzTime& clock = {}, const JazzManner& manner = {});

}  // namespace pajupilli
