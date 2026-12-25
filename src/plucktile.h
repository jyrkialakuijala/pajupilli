// A guitar, an electric bass or a banjo drawn as it is played, for -out_mp4 (src/keysvideo.h): a tile like the winds' and the
// bowed strings'. Seen by the audience: the neck to the right, the lowest string at the top, so a down stroke goes down.
//   - the instrument by its kind, to scale, still, or moving as its sound moves in the room (src/lapsway.h); the capo, if the piece's tuning has one, over its fret;
//   - the left hand: four fingers from under the neck, each on the string and the fret the player has it on (which finger is
//     the picture's own guess: a finger a fret, one laid across where there are not enough), sliding, pushing a string
//     aside as it bends; those not needed wait beside the neck;
//   - the right hand: the pick, or the bare hand, passing over the strings down or up, a trail of light behind it; or the
//     fingers, each at its own string, drawing it and going to its next one;
//   - the strings: each swings in light between the bridge and the finger.
#pragma once

#include <array>
#include <string>
#include <vector>

#include "pluckhands.h"
#include "videocanvas.h"

namespace pajupilli {

struct PluckShape {
  std::string name;
  int strings = 6, frets = 21, capo = 0;
  float scale = 0.648f;    // nut to saddle, without the capo (m)
  bool fretless = false, bar = false;  // (bar: a bottleneck in place of the fingers)
};

struct PluckPart {
  PluckShape shape;
  std::vector<PluckFrame> frames;  // in time order
};

bool pluckTileFits(const std::string& name);

class PluckTile {
 public:
  PluckTile(PluckPart part, float x, float y, float w, float h, const video::Theme& th);
  void drawStill(video::Canvas& cv) const;
  void draw(video::Canvas& cv, double t) const;
  const std::string& name() const { return part_.shape.name; }
  static float aspect() { return 2.3f; }

 private:
  struct P { float x, y; };
  enum Body { kClassical, kDreadnought, kArchtop, kSolid, kSingleCut, kBassBody, kBanjo, kSitar, kShamisen };
  struct Finger { float x, y, y1, press; };  // (mm: its tip, the last string it lies on, 1 pressed .. 0 waiting)
  using Fingers = std::array<Finger, 4>;
  struct Key { float t, y; };                // (where a finger or the pick is, in time)
  struct Stroke { float t0, t1, y0, y1; int way, group, kind; };
  enum Group { kGroupFingers, kGroupPick, kGroupStrum, kGroups };

  // Where a place on the instrument (mm) is on the picture: as it is held at rest, or, while draw() is at it, as it is now,
  // moved, turned (in light perspective) and its neck raised (LapPose).
  P place(float x, float y) const { return posed(held(), x, y); }
  using Map = std::array<float, 9>;        // (a homography, mm to px; [8] 0: at rest)
  static Map& held();                      // (this thread's, now)
  P posed(const Map& m, float x, float y) const {
    if (m[8] == 0) return {ox_ + scale_ * x, oy_ + scale_ * y};
    const float w = 1 / (m[6] * x + m[7] * y + m[8]);
    return {w * (m[0] * x + m[1] * y + m[2]), w * (m[3] * x + m[4] * y + m[5])};
  }
  Map mapOf(const LapPose& p) const;
  void makeSprite();
  void drawSprite(video::Canvas& cv, const Map& m) const;
  void drawSitar(video::Canvas& cv) const;
  void drawShamisen(video::Canvas& cv) const;
  void drawBody(video::Canvas& cv) const;  // (all that does not move on the instrument)
  float fretX(float f) const { return full_ * std::exp2(-f / 12); }        // (frets from the nut itself)
  float stringY(int s, float x) const;     // string s at rest
  float startOf(int s) const;              // where it begins at the neck's side (mm): a banjo's fifth, a sitar's chikari shorter
  float push(int s, float cents) const;    // how far aside a bend pushes it (mm)
  void leftHand();
  void rightHand();
  float shown(int group, double t) const;  // how present a way of playing is, 0 .. 1
  float actorY(const std::vector<Key>& keys, double t, float rest) const;
  void drawStrings(video::Canvas& cv, const PluckFrame& f) const;
  void drawCapo(video::Canvas& cv) const;
  void drawLeft(video::Canvas& cv, const Fingers& h) const;
  void drawRight(video::Canvas& cv, double t) const;
  void quad(video::Canvas& cv, std::vector<P> o, video::Rgb c, float gloss, float alpha = 1) const;
  // A finger: from its tip towards (bx, by), fading; press lightens its tip.
  void drawFinger(video::Canvas& cv, P tip, P tip1, P base, float r, float alpha, float light) const;

  PluckPart part_;
  const video::Theme& th_;
  float x_, y_, w_, h_;
  Body body_;
  int n_;
  float full_;                             // the whole scale (mm)
  float bridgeGap_, nutGap_;               // from string to string at the bridge and the nut (mm)
  float pluckAt_;                          // the right hand's place from the bridge (mm)
  float swingPeak_ = 1e-9f;
  std::vector<Fingers> left_;              // (one a frame)
  std::array<std::vector<Key>, 5> finger_;
  std::array<std::vector<float>, 5> hits_;  // (when each finger plucked)
  std::vector<Key> pick_, hand_;
  std::vector<Stroke> strokes_;            // all, in time order
  bool moves_ = false;
  std::vector<float> sprite_;              // (the instrument at rest, twice the size: colour x cover, cover)
  int sx_ = 0, sy_ = 0, sw_ = 0, sh_ = 0;  // (its place on the picture and its size, px)
  float scale_ = 1, ox_ = 0, oy_ = 0;      // px a mm; the bridge's middle on the picture
};

}  // namespace pajupilli
