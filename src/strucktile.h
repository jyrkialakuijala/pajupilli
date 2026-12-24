// The percussion with a pitch and the harp drawn as they are played, for -out_mp4 (src/keysvideo.h): tiles like the winds'.
//   - The vibraphone, the marimba, the xylophone, the glockenspiel (src/barstile.cc): the bars from above, the low ones at the
//     left, as the player sees them; the mallets, two or four, going from bar to bar; a bar glows as it sounds, dark at its two
//     nodes; the vibraphone's glow opens and closes with its fan, its felt comes up as the pedal lets it.
//   - The tubular bells (the same file): the tubes on their rack, the hammers at their tops.
//   - The timpani (src/timpanitile.cc): the five kettles round the player, the head lit from where it was struck, the hand that
//     stops it, each one's tuning gauge moving with its pedal.
//   - The harp (src/harptile.cc): its strings (the Cs red, the Fs blue), swinging, the fingers where they pluck, the seven pedals
//     in their three notches.
// Which mallet strikes is the picture's own, where the player does not say: the nearest that has had time.
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "struckhands.h"
#include "videocanvas.h"

namespace pajupilli {

class StruckTile {
 public:
  virtual ~StruckTile() = default;
  virtual void drawStill(video::Canvas& cv) const = 0;
  virtual void draw(video::Canvas& cv, double t) const = 0;
  const std::string& name() const { return part_.shape.name; }

 protected:
  struct P { float x, y; };
  explicit StruckTile(StruckPart part);
  P place(float x, float y) const { return {ox_ + scale_ * x, oy_ + scale_ * y}; }
  // The drawing's extent (mm) fitted into the tile.
  void fit(float x, float y, float w, float h, float left, float top, float right, float bottom);
  size_t frameAt(double t) const;
  float ringOf(const StruckFrame& f, int piece) const;  // 0 .. 1.2
  void quad(video::Canvas& cv, std::vector<P> o, video::Rgb c, float gloss, float alpha = 1) const;
  StruckPart part_;
  float peak_ = 1e-12f;
  float scale_ = 1, ox_ = 0, oy_ = 0;
};

bool struckTileFits(const std::string& name);
float struckTileAspect(const std::string& name);
std::unique_ptr<StruckTile> makeStruckTile(StruckPart part, float x, float y, float w, float h);
std::unique_ptr<StruckTile> makeBarsTile(StruckPart part, float x, float y, float w, float h);
std::unique_ptr<StruckTile> makeTimpaniTile(StruckPart part, float x, float y, float w, float h);
std::unique_ptr<StruckTile> makeHarpTile(StruckPart part, float x, float y, float w, float h);

// The mallets' ways over a piece: each stroke given to one of them, and where each is in between.
class MalletWays {
 public:
  struct Stroke { double t; float x, y, force; int hand; };
  struct Pose { float x, y, lift, hit; };  // (mm; lift 0 on the bar .. 1 up; hit: the last stroke's light, 1 .. 0)
  // reach: how far one goes easily in a moment (mm). most: 2 or 4 (4 only if more than two strike together).
  void plan(std::vector<Stroke> strokes, float reach, int most);
  int count() const { return int(way_.size()); }
  Pose at(int mallet, double t) const;

 private:
  std::vector<std::vector<Stroke>> way_;
};

}  // namespace pajupilli
