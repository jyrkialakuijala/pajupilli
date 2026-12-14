// (-play) The recorder player's instruments: a General MIDI recorder part (program 75) is played on
// the soprano, alto, tenor or bass recorder (src/designs.cc), as its notes ask.
//   - Several channels of recorders (a consort): each channel on one instrument, the first of
//     soprano, alto, tenor, bass whose compass holds every note of the channel. A channel no one
//     instrument holds is played as a channel alone:
//   - One channel of recorder: phrase by phrase, each whole phrase on the first of soprano, alto,
//     tenor, bass whose compass holds all of it. A phrase wider than any one compass is parted at
//     its best breath (the longest silence, else the longest note's end with nothing held over
//     it), and the parts again, until each is held by one; a chord too wide is shared note by note.
// A phrase ends where the director reads its end (a note's kCuePhraseEnd) with nothing held over
// it, or at a silence of PJ_RECORDER_BREATH (0.4 s). Notes under F3 or over D7 are taken by octaves.
// Chosen on the sounding keys, as the file writes them (no octave transposition).
#pragma once

#include <vector>

#include "instrument.h"

namespace pajupilli {

struct RecorderNote {
  double on, off;   // s
  int key;
  bool last;        // the director's last note of a phrase
  int which = -1;   // chosen: 0 soprano, 1 alto, 2 tenor, 3 bass (kRecorderNames)
};

constexpr int kRecorders = 4;
extern const char* const kRecorderNames[kRecorders];

// The first recorder whose compass holds lo .. hi (sounding); -1: none. treble: the alto tried
// first (a Baroque reading's: OrchestraReview, the recorder maker, "a Baroque player would take the
// treble, the instrument this literature was written for"), then soprano, tenor, bass.
int recorderFor(int lo, int hi, bool treble = false);
// One channel's notes, by their onset: chooses each one's recorder. whole: the channel on one
// instrument if one holds it (a consort's). treble: as recorderFor's (PJ_RECORDER_TREBLE 0: never).
// Returns the phrases (and parts of phrases) counted.
int chooseRecorders(std::vector<RecorderNote>* notes, bool whole, bool treble = false);

}  // namespace pajupilli
