// The volume line (VolumeLines.md): a part that holds its tone plays one continuous line of level
// through its notes, its long notes and its rests, not a level for each note. The director writes
// wishes (dB, at each moment, with a weight); the line is the smoothest curve near them: the
// least of sum w (x - y)^2 + lambda sum (x'')^2, each kind of wish with its own slowness.
//   - the piece and the section: where the band is full, how high this phrase stands (bars);
//   - the phrase: up to its goal, away from it (a bar);
//   - the gesture: the contour, a leaned note, a long note's own course (a beat);
//   - the rests: no wish there, so the line goes on through them to where it is heading.
// The accompaniment takes the larger share of its line from the foreground's, a little under it.
#pragma once

#include <utility>
#include <vector>

namespace pajupilli {

struct LineWish {
  long on, off;                 // ticks
  int key, vel;
  double weight = 0;            // the place in the bar
  double diss = 0;              // a dissonance leaned on (0..1)
  bool resolves = false;        // ... its resolution
  bool chord = false;           // one of a chord's
  bool first = false, last = false;  // a phrase's
  double fileDb = 0, fileEndDb = 0;  // the file's own line (its velocities read: src/velline.h)
  double ownDb = 0, ownEndDb = 0;    // the style's own speech for this note (the Baroque winds')
};
struct LinePart {
  int ch = 0;
  std::vector<LineWish> notes;
  double size = 1;       // of its own shaping
  double slope = 0;      // dB an octave its instrument grows by itself going up
  bool melodic = true;   // a line (not a pad's chords)
};
struct LineSetting {
  int div = 480;
  long bar = 1920, end = 0;     // ticks
  double quarter = 0.5;         // s, the piece's usual
  int style = 0;                // 0 Baroque, 1 Classical, 2 Romantic, 3 jazz, 4 pop, 5 a Baroque solo on a bow
  std::vector<std::pair<long, long>> phrases;
  std::vector<std::pair<long, double>> base;  // (tick, dB) the piece's own level, for everyone: linear between
  std::vector<std::pair<long, double>> busy;  // (tick, dB) the band's fullness
  // A conductor (an orchestra, director.h Direction::conducted): how much the phrase is theirs (0: each
  // part's own) and, for each of `phrases`, their goal (a tick; -1: none): a part's goal is drawn to it,
  // and the accompaniment follows the tune's line the more.
  double conductor = 0;
  std::vector<long> goals;
  // How far the accompaniment stands under the foreground's line (dB; < 0: PJ_LINE_UNDER's, 1). A string ensemble alone
  // (a quartet, a trio: every part bowed) gives its tune more room: PJ_LINE_UNDER_STRINGS (2.5), the director's.
  double under = -1;
};
struct PlannedLine {
  int ch;
  std::vector<std::pair<long, float>> db;  // (tick, dB about as written)
  int goals = 0, shaped = 0;
};
struct LinePlan {
  std::vector<PlannedLine> parts;
  std::vector<int> foreground;  // per bar: the part (index) in the foreground (-1: none)
  int handovers = 0;
};
LinePlan planVolumeLines(const std::vector<LinePart>& parts, const LineSetting& s);

// x: the smoothest curve near y (weights w), a wish of a period T (in samples) halved.
std::vector<double> smoothLine(const std::vector<double>& y, const std::vector<double>& w, double T);

// The level does not sink while a vibrato waits or comes in (Lines.md 5.2, the owner's): per
// note (on, off, the vibrato's delay from its start or < 0; s), the line (s, level) is held where
// it would sink, and goes on from there, back on its course within `back` s after. Returns the notes held.
struct VibHold { double on, off, delay, rate; };
int holdUnderVibrato(std::vector<std::pair<double, float>>& line, const std::vector<VibHold>& notes, double dt);

// A wind's practised loudness (src/linemap_data.h, tools/linemap.py): dB of its tone at this key and
// breath (0..1) over the instrument's own smooth scale at the middle breath. False: not practised.
bool windLoudness(const char* inst, int key, double breath, double& db, double& midDb);

}  // namespace pajupilli
