// An orchestra tuning before it plays: the oboe's A, the families one after another, the strings' open strings in
// fifths. Three steps, each of use alone:
//   planTuneup    who sits where, and what each player does when (a list of notes: no sound yet);
//   renderTuneup  the plan played by the program's own instruments, every player a model of its own, in one hall;
//   tuneupMain    -tuneup [SPEC] -o FILE.wav.
//
// The order (form ritual): the oboe's A alone; the woodwinds; the oboe again, the brass (their A, then a B flat, an F or a
// fifth to try); the oboe a third time, the concertmaster, the low strings, then all of them: the A by itself, then
// two neighbouring strings under one bow, one of them drawn into the pure fifth; each player stops when content, so it
// thins out by itself. (form together: the oboe, then everyone at once: a short scene of 8 .. 20 s.) The time given is
// filled, not stretched: a player listens, plays, and tries again at a person's pace, whatever the length.
//
// What makes it sound so:
//   - nobody is in tune at first: each wind and each string has its own error (a normal draw: the winds' standard deviation
//     9 cents, the A strings' 8, the others' 12; three times that at most), heard for a while, then turned towards the pitch
//     in one or two moves, the first of them often a little too far; what is left is a cent or two;
//   - the strings: open strings, a light bow over the fingerboard's end and not by the bridge (the director's colour towards
//     the fingerboard, soft keys), no vibrato; the double basses by their natural harmonics, two strings' at the same pitch;
//   - no vibrato in the winds, soft, with breaths between.
// Pitches are sounding ones. The A is the program's (-pitch, 440 Hz).
//
// The players hear the hall in their plan only: the models are played dry and side by side, then put in the hall, so the
// air of the others does not act on their bores as it does in an Ensemble (silent instruments do not ring along).
#pragma once

#include <string>
#include <vector>

namespace pajupilli {

struct TuneupSpec {
  bool together = false;    // (form: ritual or together)
  int way = 0;              // (form: widen 1, narrow -1: the tuning as a figure for what widens or narrows, Planner::spread)
  double secs = 45;         // to the last note's end or a little less; the hall rings on after it
  double size = 1;          // the strings' number x this (1: 8 7 5 5 4)
  double stir = 0.35;       // how many of the winds try a soft note or two again under the strings (0 .. 1)
  double detune = 1;        // the first errors x this (0: all in tune from the start)
  unsigned seed = 1;        // another evening
  bool woodwinds = true, brass = true, strings = true;  // (the oboe gives its A in any case)
  std::string room = "concert";
};

// One key of one player. Its pitch: from `cents` off, held until `turn` (s from its start), then to `to` within `glide` s.
struct TuneupNote {
  int player;
  double t, len;            // s
  int key, vel;             // the sounding pitch (MIDI), the velocity
  double cents = 0, to = 0, turn = 0, glide = 0;
  int string = -1;          // a bowed string's: 0 the lowest .. 3
  int harmonic = 0;         // ... its natural harmonic (0: the open string itself)
  bool join = false;        // ... under the bow already on the neighbouring string: a double stop
};

struct TuneupPlayer {
  const char* inst;         // (findInstrument)
  const char* family;       // "strings", "woodwinds", "brass"
  double x;                 // m across the stage, - the audience's left
  int row;                  // 0 the strings, 1 the woodwinds, 2 the brass: further back
};

struct TuneupPlan {
  std::vector<TuneupPlayer> players;
  std::vector<TuneupNote> notes;  // by their start
  double secs = 0;                // with the hall's end
};

TuneupPlan planTuneup(const TuneupSpec& spec);
// 48 kHz, stereo, interleaved; -20 dB RMS over its loudest 3 s, its peak at most -3 dB.
std::vector<float> renderTuneup(const TuneupPlan& plan, const TuneupSpec& spec);
// spec: "form=together,secs=12,size=1.5,stir=0.3,detune=1,seed=2,players=strings+brass,room=hall" (any of them; "" or
// "-": the usual). planFile: the plan as a table (tab-separated, one line a note), for who shows it. 0: well done.
int tuneupMain(const std::string& spec, const char* out, const char* planFile);

}  // namespace pajupilli
