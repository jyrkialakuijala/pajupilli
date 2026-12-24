// A woodwind drawn as it is played, for -out_mp4 (src/keysvideo.h): one tile an instrument, one alone filling the
// picture, several set side by side as an orchestra's.
//
// What is drawn is the model's own state, simplified:
//   - the instrument from its bore and its holes as built (Tube::windShape), folded where the real one is (the
//     bassoon's boot, the saxophones' bow), wider than true so that the keys read, lengthwise to scale;
//   - the keys by their holes' openings: a pad swings off its hole and back, a finger hole is covered by a small pale
//     disc where a finger would lie; no hand, no player;
//   - the sounding air column: a warm light along the bore from the reed, dimmed at each open hole by how much of the
//     column's wave ends there, so its length is the note; its strength the breath's pressure, the vibrato in it;
//   - the lungs: they empty by the air the reed drew (WindFrame::air) and fill in the rests (the model has no
//     breathing in: that part is the picture's own); lit by the breath's pressure;
//   - the throat between the lungs and the lips, a valve in it (the owner, 2026-12-23): a disc on a pivot, standing open
//     while the tone is straight, turning towards shut and back with each pulse of the player's own vibrato, as far as
//     that is deep (whoever makes it: the breath, or a saxophonist's jaw);
//   - the pose: the instrument swings about the lips as the room hears it swing (HeldAim, Performer::project), at its
//     true angles; one that sounds from a still point (moves false) stands still.
#pragma once

#include <string>
#include <vector>

#include "videocanvas.h"
#include "windshape.h"

namespace pajupilli {

struct WindPart {
  WindShape shape;
  std::vector<WindFrame> frames;  // in time order
};

// Whether there is a tile for it: a woodwind with keys or finger holes along one bore (not a bagpipe, a pan flute, an
// ocarina, a bottle); a trumpet, a trombone.
bool windTileFits(const WindShape& s);
// "english-horn" -> "English horn".
std::string windLabel(const std::string& name);

class WindTile {
 public:
  // In the rectangle (x, y, w, h); the label's room, if any, is left out of it by the caller.
  WindTile(WindPart part, float x, float y, float w, float h, const video::Theme& th);
  // What never moves, once on the background; then each frame's over a copy of it.
  void drawStill(video::Canvas& cv) const;
  void draw(video::Canvas& cv, double t) const;
  const std::string& name() const { return part_.shape.name; }
  bool still() const { return still_; }  // (its sound's place never moves)

 private:
  struct P { float x, y; };
  struct Look { video::Rgb base, deep, metal, light; float gloss; };
  // A round body along a line: its points (mm, the lips at 0, y down), its half width at each, flat 0 (a cylinder) .. 1.
  struct Limb { std::vector<P> at; std::vector<float> half; video::Rgb base, deep; float gloss, flat; };
  struct Key { P at, away; float r, hole; float x; bool finger, vent; };
  // The pose on the picture: the axis turned by `turn` (radians, clockwise), its length seen x `along`.
  struct Pose { float turn = 0, along = 1; P at = {0, 0}; };  // (at: the lips' way from their place, mm)

  // Brass (src/brasstile.cc). A run of tube the air goes through: lit with the note; one of a valve's loop with its
  // valve; one on the slide moved with it; one that stretches between, its far end moved.
  struct Run { std::vector<P> at; int valve = -1; bool slides = false, stretches = false; };
  struct Piston { P top; float way, r; bool rotor; };  // a valve: its button (or its rotor's middle), its way down (mm)
  void buildBrass();
  void drawBrassParts(video::Canvas& cv, const Pose& q, const WindFrame& f) const;   // (what moves on it)
  void drawBrassColumn(video::Canvas& cv, const Pose& q, const WindFrame& f, float level) const;
  void drawLips(video::Canvas& cv, const Pose& q, float level) const;
  bool brass_ = false;
  std::vector<Run> runs_;
  std::vector<Piston> pistons_;
  std::vector<Limb> slideLimbs_;           // the outer slide, in 1st position
  float slideMost_ = 0, chestY_ = 0;       // (how far it goes out in the piece, mm; the chest lower by this, mm)
  void build();
  P boreAt(float x) const;                 // the bore's middle x mm from the top (mm)
  P place(P p, const Pose& q) const;       // (mm -> px)
  Pose poseOf(const WindFrame& f) const;
  WindFrame frameAt(double t) const;
  float breathAt(double t) const;          // the lungs' fill, 0 .. 1
  void prepareBreath();
  void drawShadow(video::Canvas& cv, const Pose& q, const std::vector<Limb>& limbs) const;
  void drawLimb(video::Canvas& cv, const Limb& l, const Pose& q) const;
  void drawBody(video::Canvas& cv, const Pose& q) const;
  void drawColumn(video::Canvas& cv, const Pose& q, const WindFrame& f, float level) const;
  void drawKeys(video::Canvas& cv, const Pose& q, const WindFrame& f, float level) const;
  void drawChest(video::Canvas& cv, const Pose& q, const WindFrame& f, float fill, float level) const;

  WindPart part_;
  const video::Theme& th_;
  float x_, y_, w_, h_;
  Look look_{};
  float end_ = 0;                          // the bore's length (mm)
  float foldAt_ = -1, foldGap_ = 0;        // where it turns back up (mm from the top; < 0: straight), its legs apart
  std::vector<P> crook_;                   // the crook from the lips to the body (mm), evenly by its length; empty: none
  float crookEnd_ = 0;                     // ... the bore's length in it
  std::vector<Limb> limbs_;
  std::vector<Key> keys_;
  float wide_ = 1.6f;                      // the body's width over the true one
  float lean_ = 0;                         // the turn it is held at (radians)
  bool still_ = true;
  float scale_ = 1;                        // px a mm
  P lips_{};                               // on the picture
  float lungPeak_ = 1;                     // a loud breath (Pa): one in twenty blown moments is over it
  float chestX_ = 0, chest_ = 1;           // the lungs' and the throat's place beside the lips (mm), their size x this
  std::vector<std::pair<double, float>> breath_;
};

}  // namespace pajupilli
