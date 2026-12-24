// What a percussionist or a harpist does, for -out_mp4's tiles (src/strucktile.h): each stroke or pluck as it is made, and the
// bars, the tubes, the drums or the strings as they are now. Read only: nothing of it is heard. Kept only while `recording`.
#pragma once

#include <string>
#include <vector>

namespace pajupilli {

struct StruckTouch {
  int piece = 0;          // the bar, the tube, the drum, the string (from the lowest)
  float force = 0.5f;     // 0 .. 1
  float r = 0;            // (a drum: how far from its middle, of its radius)
  int hand = -1;          // 0 left, 1 right; -1: not said (the tile deals them)
};

struct StruckFrame {
  double t = 0;                      // s in the written sound
  std::vector<float> ring;           // how strongly each piece sounds (any unit, the same for one instrument)
  float tune[7] = {};                // the drums' pitches (MIDI, cents in); the harp's pedals (D C B E F G A: -1 flat .. 1 sharp)
  bool hand[7] = {};                 // a hand lies on the drum
  float felt = 0, fan = 1;           // the vibraphone's damper bar (1 on the bars) and its discs (1 open .. 0 closed)
  bool leans = false;                // a harp moved by its player (src/harplean.h) ...
  float lean = 0;                    // ... its turn about its hind feet (radians, + towards the player)
  std::vector<StruckTouch> touches;  // since the frame before
};

struct StruckShape {
  std::string name;
  int pieces = 0, low = 0;    // how many, the lowest one's key (MIDI)
  std::vector<float> size;    // (a harp's strings: their lengths, m; the drums: lowest and highest pitch, two each)
};

struct StruckPart {
  StruckShape shape;
  std::vector<StruckFrame> frames;  // in time order
};

class StrikingHands {
 public:
  static inline bool recording = false;
  virtual ~StrikingHands() = default;
  virtual bool struckShape(StruckShape* s) const = 0;  // false: not one with a picture
  virtual void struckNow(StruckFrame* f) const = 0;
  void takeStrikes(std::vector<StruckTouch>* to) { to->clear(); to->swap(strikes_); }

 protected:
  void struck(int piece, double force, double r = 0, int hand = -1) {
    if (recording) strikes_.push_back({piece, float(force), float(r), hand});
  }

 private:
  std::vector<StruckTouch> strikes_;
};

}  // namespace pajupilli
