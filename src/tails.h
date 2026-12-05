// The tail and the start (Phrasing.md 2.2): on an instrument whose note dies away (the pianos, the
// harp, the celesta, the vibraphone, the guitars, the kalimba, the dulcimer), a pianist makes a line
// sing by striking each note against what is left of the last one, not as hard as written whatever
// is left. src/decay_data.h has what is left (by key, at 0.25 .. 4 s) and what a velocity is worth.
//
// Per part, its line: each onset's top note (a chord's top, not one a higher note sounds over, held by
// its key or by the pedal while within 15 dB of its start: src/voicing.h soundsOver;
// a part that strums its chords, a guitar's, only where it plays single notes). For each line note
// whose previous line note still sounds (its key held, or the sustain pedal down from its release
// on), at the new note's start:
//   - the tail is the previous note's level (its velocity's) and the table's decay by then;
//   - where the new note would land more than 9 dB over it, with no reason to (a phrase's first note,
//     its highest, a leap up of a fourth or more, a written accent: over both neighbours by 8 or
//     more), it is eased down by 0.4 of the excess, at most 1.5 dB: the bump of a fresh hammer over
//     a sung line, a long note's next one in the treble most (more than that and a slow line's every
//     note is eased alike, its phrase starts left standing out: a chorale at 72 a minute, 12 of 15);
//   - where it would land more than 8 dB under the tail of a note 0.4 s old or more (a soft note
//     after a loud long one: lost in it), it is lifted to 6 dB under the tail, at most 4 dB, unless it
//     is the phrase's last note (its taper) or the file writes a falling line there (three notes
//     falling or more). Not nearer: a new attack at another pitch is heard a few dB under a tail (a
//     played jazz line's soft notes after its accents, 0.1-0.2 s apart, 2-7 dB under: meant, kept);
//   - line notes under 0.1 s apart are a chord spread or a grace, not a line's step: left alone;
//   - where the tail is gone (under -20 dB: the banjo's, the marimba's, the xylophone's after a
//     moment, a grand's top octave's after 0.2 s), nothing: the new note is a new start (at -30 a
//     played treble run rising 0.2 s a note had each note eased), the line phrased by its accents;
//   - the change goes to the line note's whole chord (the hand moves as one).
// Always at the reference: the written velocities (no drift of a line down through its eases). A
// file with its own performance (played) at half the strength.
// PJ_TAILS (1: as above; 0: off; other values scale the eases and lifts).
#pragma once

#include <utility>
#include <vector>

namespace pajupilli {

struct TailNote {
  double t, off;  // (s; off: the key's release)
  long tick;
  int ch, key, vel;
};

struct TailPart {
  const char* name = nullptr;          // the instrument (its row in src/decay_data.h); null: not matched
  std::vector<std::pair<double, double>> pedal;  // (down, up) s: the sustain pedal's
};

struct TailStats { int eased = 0, lifted = 0, line = 0; double easedDb = 0, liftedDb = 0; };

// The notes sorted by t; vel the velocities as they are now (written, voiced). phrases: the
// director's (start, end) ticks, or empty. played: the file has its own performance.
// Returns each note's new velocity (0: as it is).
std::vector<int> planTails(const std::vector<TailNote>& notes, const TailPart part[16],
                           const std::vector<std::pair<long, long>>& phrases, bool played, TailStats* st = nullptr);

// What is left of a note of the instrument after t s (dB against its loudest; 0 before the table's
// first point is reached, -90 at most). Rows smoothed (a vibraphone's motor, an FM piano's beating).
double tailDb(const char* name, int key, double t);
bool tailInstrument(const char* name);

}  // namespace pajupilli
