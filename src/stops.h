// Double stops: which notes one bowed instrument's left hand can stop together, and on which
// strings (research/solo_or_section.md). The bow touches two neighbouring strings at once (three
// only for a moment, pressed hard), so the notes of a chord lie on neighbouring strings, low to
// high, one string each; and the stopping fingers of one hand reach only so far along the
// fingerboard: a hand's span, in metres, not in semitones (the same fingers reach a tenth high up
// the neck and only an octave and a half-step low on it).
//   - A note on its string: from the open string up to the instrument's highest stop.
//   - The fingers' span: the distance between the lowest and the highest stopping finger (an open
//     string needs none), at most `reach` (violin 0.11 m: a tenth in the first position, the
//     stretch players train for; viola 0.12; cello 0.135, its extended position; double bass 0.13).
//   - Of the fingerings that do, the lowest position, the narrowest hand, open strings welcome.
#pragma once

#include <vector>

namespace pajupilli {

struct StopHand {
  int open[4] = {55, 62, 69, 76};  // the open strings, low to high (MIDI)
  int top = 96;                    // the highest stopped note
  double length = 0.328;           // the string's sounding length, open (m)
  double reach = 0.11;             // the hand's span along the fingerboard (m)
};
// The violin family's hands (violin, fiddle, viola, cello, contrabass: the strings their specs',
// src/bass.cc; src/bassinst.cc); a violin's for another name.
StopHand stopHand(const char* inst);

// The fingering of keys (any order, distinct, at most 4) as one chord: string[i] for keys[i], true
// if they can be stopped together. cost: the lower the easier (the position, the hand's span).
bool fingerChord(const StopHand& h, const int* keys, int n, int* string, double* cost = nullptr);
// The fingers' span of a fingering (m), for the reasons the director gives.
double chordSpan(const StopHand& h, const int* keys, const int* string, int n);

}  // namespace pajupilli
