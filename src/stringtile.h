// A bowed string instrument drawn as it is played, for -out_mp4 (src/keysvideo.h): a tile like the winds' (src/windtile.h).
//
// The instrument from the front, its scroll up, to scale; no player. What moves is the model's own state (StringFrame):
//   - the bow: where its hair touches the string, how far from the bridge, down-bow and up-bow, its turns where the
//     player's are; between the strokes it is lifted and carried to the next one's place; plucked for long, it is away;
//   - the left hand: a pale disc where a finger stops a string, rocking with the vibrato (twice the true way, to be seen);
//     a harmonic's a ring;
//   - the strings: each swings as wide as its first modes do (drawn wider than true), from the bridge to the finger.
// The bow's slope over the string crossings is the picture's own: seen from the front the true one lies in the depth.
#pragma once

#include <string>
#include <vector>

#include "videocanvas.h"

namespace pajupilli {

struct StringShape {
  std::string name;
  bool section = false;                  // (one drawn for the many)
  float open[4] = {};                    // the open strings' lengths (m), low to high
  float notch = 0.011f, hair = 0.65f;    // their spacing on the bridge, the bow hair's length (m)
};

struct StringFrame {
  double t = 0;           // s in the written sound
  float hairAt = -1;      // where the strings touch the hair, m from the frog; < 0: not bowed yet
  bool bowed[4] = {}, harmonic[4] = {};
  float place[4] = {};    // the bow from the bridge (m)
  float length[4] = {};   // the sounding length (m)
  float cents[4] = {};    // the finger's vibrato now
  float swing[4] = {};    // the string's swing (m)
  bool bowing() const { return bowed[0] || bowed[1] || bowed[2] || bowed[3]; }
};

struct StringPart {
  StringShape shape;
  std::vector<StringFrame> frames;  // in time order
};

bool stringTileFits(const std::string& name);  // the violin family by name

class StringTile {
 public:
  StringTile(StringPart part, float x, float y, float w, float h, const video::Theme& th);
  void drawStill(video::Canvas& cv) const;
  void draw(video::Canvas& cv, double t) const;
  const std::string& name() const { return part_.shape.name; }
  static float aspect(const std::string& name);  // the tile's best width over its height
  static std::string label(const std::string& name);

 private:
  struct P { float x, y; };
  // The body (mm): the strings' length, the body's, its top edge to the bridge, its widths, the board's end and the nut.
  struct Build { float string, body, stop, upper, waist, lower, boardEnd, boardWide, nutWide, head, endpin; bool frogLeft; };
  struct BowPose { float hairAt, x, y, slope, lift, there; };  // (mm; lift 0 on the string .. 1; there 0 away .. 1)
  static Build buildOf(const std::string& name);
  void prepareBow();
  P place(float x, float y) const { return {ox_ + scale_ * x, oy_ + scale_ * y}; }
  P stringAt(int s, float y) const;        // string s at y (mm)
  float edge(float x) const;               // the bow fades towards the tile's sides
  void drawStrings(video::Canvas& cv, const StringFrame& f) const;
  void drawBow(video::Canvas& cv, const BowPose& b) const;

  StringPart part_;
  const video::Theme& th_;
  float x_, y_, w_, h_;
  Build b_;
  std::vector<BowPose> bow_;  // (one a frame)
  float swingPeak_ = 1e-4f;
  float scale_ = 1, ox_ = 0, oy_ = 0;  // px a mm; the bridge's middle on the picture
};

}  // namespace pajupilli
