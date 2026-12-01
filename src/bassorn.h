// The bassist's left-hand ornaments and slurs (-play; the owner's texts of 2026-12-01, research/double_bass.md "left hand"): played into the
// file's own notes, no note added, none moved off its pitch. By the style:
//   jazz    a half step slid (low) into the root or the third as a chord arrives, 1 note in 6 of those that may; the skips' quick steps slurred
//           (a half or whole step on one string); a fall at a phrase's end; on the electric now and then a hiccup (main, upper, main; the upright's came out
//           sour, its string not settling back on the note);
//   blues   the minor third lingered on, then up into the major third, where the chord has the flat seventh; slurs as in jazz; its notes short in
//           a shuffle (the space is the groove), long in a slow one, and a little behind the beat.
// Upright: a one-finger slide low on the neck, a hammer higher up. Electric: a hammer. A part on the grid only.
// PJ_BASS_ORN scales how often (0: none), PJ_BASS_SLURS the slurs, PJ_BLUES_SHORT (x) and PJ_BLUES_BACK (ms) the blues's note lengths and time.
#pragma once

#include <string>
#include <vector>

namespace pajupilli {

struct BassOrn {
  enum Kind { kGrace, kSlur, kFall, kHiccup };
  double t = 0;       // the onset (s)
  int key = 0;
  Kind kind = kGrace;
  int from = 0;       // a grace's start (semitones from the key); a slur's key before
  double wait = 0;    // s on the first pitch
  double secs = 0.02; // the move (a hammer 12 ms, a slide longer); a fall's length
  double at = 0;      // a fall: s after the onset
};
struct BassOrnNote { double t, off, beat; int key, vel; bool dead; };
struct BassOrnPlan {
  std::vector<BassOrn> orn;                 // by onset
  std::vector<double> shorten;              // per note: x its length (1: as written)
  double back = 0;                          // the whole part, s late (blues)
  bool blues = false;
  std::string summary;
};
// band: the other players' notes (t, off, key); beatLen: a quarter (s); bar: quarters; style: 1 jazz, 2 blues (else none); electric: frets.
struct BassOrnBand { double t, off; int key; };
BassOrnPlan planBassOrn(const std::vector<BassOrnNote>& notes, const std::vector<BassOrnBand>& band, double beatLen, double bar, int style, bool electric, int seed);
// Blues: the chords' roots on I, IV and V mostly, the flat seventh in most of the bars with chords.
bool readsBlues(const std::vector<BassOrnNote>& bass, const std::vector<BassOrnBand>& band, double bar, std::string* why);

}  // namespace pajupilli
