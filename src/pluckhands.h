// What the two hands of a guitarist, a bassist or a banjo player do, for -out_mp4's tile (src/plucktile.h): each stroke as it
// is made, and the strings as they are now. Read only: nothing of it is heard. Kept only while `recording`.
#pragma once

#include <algorithm>
#include <vector>

#include "guitar.h"
#include "lapsway.h"

namespace pajupilli {

struct PluckTouch {
  // kThumb .. kLittle a finger; kFingers: the player does not say which (the tile deals them); kPick a pick; kStrumming the bare
  // hand passing over; kLeft the left hand alone (a hammer-on, a pull-off).
  enum Hand { kThumb, kIndex, kMiddle, kRing, kLittle, kFingers, kPick, kStrumming, kLeft };
  enum Kind { kPlain, kDead, kSlap, kPop };
  int string = 0, hand = kFingers, way = 1;  // (way: +1 down, towards the high strings; -1 up)
  int kind = kPlain;
};

struct PluckFrame {
  static constexpr int kStrings = 6;
  double t = 0;                       // s in the written sound
  bool down[kStrings] = {};           // a finger of the left hand is on the string
  float fret[kStrings] = {};          // where it ends (frets from the nut or the capo; between two while a finger slides)
  float bend[kStrings] = {};          // pushed aside (cents)
  float swing[kStrings] = {};         // how far it swings (any unit, the same for one instrument)
  bool moves = false;                 // the instrument moves in the room (src/lapsway.h), now so:
  LapPose pose;
  std::vector<PluckTouch> touches;    // the strokes since the frame before
};

class PluckingHands {
 public:
  static inline bool recording = false;
  virtual ~PluckingHands() = default;
  virtual void handsNow(PluckFrame* f) const = 0;
  void takePlucks(std::vector<PluckTouch>* to) { to->clear(); to->swap(plucks_); }

 protected:
  void plucked(int string, int hand, int way = 1, int kind = PluckTouch::kPlain) {
    if (recording) plucks_.push_back({string, hand, way, kind});
  }
  static void stringsNow(const Guitar& g, int strings, PluckFrame* f) {
    for (int s = 0; s < std::min(strings, PluckFrame::kStrings); ++s) {
      f->fret[s] = float(g.stopped(s)), f->bend[s] = float(g.bent(s));
      f->swing[s] = float((g.modeAmp(s, 1) + 0.5 * g.modeAmp(s, 2)) / std::max(20.0, g.frequency(s)));
    }
  }

 private:
  std::vector<PluckTouch> plucks_;
};

}  // namespace pajupilli
