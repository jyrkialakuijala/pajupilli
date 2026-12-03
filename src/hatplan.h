// The drummer's foot on the hi-hat pedal (Hihat.md 7): how far the hat opens for each of the file's
// open strokes (46) and how loosely it is held for its closed ones (42). General MIDI has no
// half-open key; the drummer reads it from the style, the section and the time a stroke has.
//
//   - The lift has its time. An open stroke closed again soon (the next hat stroke a 42 or a 44)
//     is opened only as far as the foot can go and come back in that time: the foot's full lift
//     takes PJ_HH_HALF_LIFT (0.25 s) less 20 ms: at 120 bpm a sixteenth's bark opens 0.42 of the
//     way (the plates still chattering: half open), an eighth's 0.92. Every style; a run of open
//     strokes, or one left ringing, as written.
//   - Rock and pop, the loud sections washier: where the band is 2 dB or more over the piece's
//     median (by the bar, two bars smoothed) and the hat keeps the time (four closed strokes in the
//     bar or more), the closed strokes are held loosely, the foot only resting: rock (the director's
//     amped piece) up to PJ_HH_HALF_WASH (0.6) of the way to the plates just resting on each
//     other, pop half that, growing with the level (full at 6 dB over). Not with brushes, not in
//     jazz, not in a four-on-the-floor (disco) piece, whose closed hats stay tight against its opened
//     off-beats.
//   - Quiet sections open less: under a band 3 dB or more below its median, an open stroke at
//     most PJ_HH_HALF_QUIET (0.5) of the way (not in jazz).
//   - A file that moves the foot itself (CC 4 on the drum channel) is played as it says.
// PJ_HH_HALF=0: the strokes as written (each 46 all the way open, each 42 pressed).
#pragma once

#include <string>
#include <vector>

#include "drumkit.h"

namespace pajupilli {

struct HatSetup {
  bool jazz = false;     // a jazz reading (the director's)
  bool rock = false;     // rock, funk, blues (the director's amped piece)
  bool pop = false;      // the pop verdict (src/popmode.h)
  bool brushes = false;  // the Brush kit
  double bpb = 4;        // quarter notes a bar
};
// For every drum-channel 42 and 46 among `notes`, in their order: the foot for it (-1: as written).
// A 42: how loosely it is held, 0 pressed .. 1 the upper plate just resting on the lower; a 46: the
// foot's height, 0 .. 1 all the way (HiHatPlayer::footNext).
std::vector<double> planHats(const std::vector<DrumPlanNote>& notes, const std::vector<DrumTempo>& tempo, const HatSetup& s,
                             std::string* said);

}  // namespace pajupilli
