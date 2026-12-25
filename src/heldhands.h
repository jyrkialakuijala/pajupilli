// What is held, hung, squeezed, blown or sung, for -out_mp4's tiles (src/heldtile.h): how the instrument stands in the room now
// (its Mover's pose, the one that is heard) and what its player does with it. Read only: nothing of it is heard.
#pragma once

#include <string>
#include <vector>

#include "lapsway.h"

namespace pajupilli {

struct HeldFrame {
  double t = 0;          // s in the written sound
  LapPose pose;          // (m, radians)
  std::vector<float> v;  // the instrument's own, each kind its own (HeldHands::heldNow)
};

struct HeldNote { double t, off; int key; float force; };  // (off < 0: not let go yet; force 0 .. 1)

struct HeldPart {
  int piece = 0;                  // (a soloist's part in a choir: 0 bass .. 5 soprano; a tonewheel organ's: 1 its console is drawn beside it)
  std::string name, label;        // (label: said in place of the kind's own)
  std::vector<HeldFrame> frames;  // in time order
  std::vector<HeldNote> notes;    // the strokes or the keys, in time order
};

// A player who tells more than the pose and the keys:
//   the accordion and the bandoneon: how far the bellows are open (0 .. 1), their way (+1 closing, -1 opening), their pressure (Pa);
//   the harmonica: its holes, the breath (Pa, + blown, - drawn), the hands' opening (m), the slide (0 .. 1), each hole's lips (0 .. 1);
//   the koto: for each string how far it is pressed up (semitones), how strongly it sounds, its pitch when open (MIDI), and last the
//   strokes so far, the last one's string and finger (KotoFinger).
//   the blown ones (the bagpipe, the pan flute, the ocarina, the bottles; keysVideoHeld): 1 while blowing, the breath or the bag (Pa),
//   the aim down and to a side (radians), each hole's opening (0 .. 1).
class HeldHands {
 public:
  virtual ~HeldHands() = default;
  virtual bool heldNow(std::vector<float>* v) const = 0;  // false: nothing to tell
};

}  // namespace pajupilli
