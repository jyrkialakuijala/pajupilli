// What is held, hung, squeezed, blown or sung, drawn as it is played, for -out_mp4 (src/keysvideo.h): tiles like the winds'. All that
// moves in the room moves so in the picture, by the same pose that is heard and at its own scale:
//   - the hand percussion, the drums in the lap, the orchestra's cymbals, the hung gongs (src/handtile.cc): the castanets turning from
//     their faces to their edges, the pair of cymbals clashing edge-on and opening to the audience, the beater or the hand at each stroke;
//   - the church bells swinging from their beam, the handbells rung, the steel pan with its lit notes (src/belltile.cc);
//   - the accordion, the bandoneon, their bellows as far open as the player has them; the harmonica in the hands (src/bellowstile.cc);
//   - the koto, the hammered dulcimer, the kalimba and the mbira (src/zithertile.cc);
//   - the bagpipe, its bag pressed, its drones and its chanter; the pan flute, the ocarina, the bottles (src/blowntile.cc);
//   - the solo singer, in a gown or a tailcoat, the lungs, the folds and the mouth as they are sung with (src/solotile.cc);
//   - the sound effects' small scenes, the church organ's front pipes (src/scenetile.cc);
//   - the tonewheel organ, its rotary speakers round it, each horn and drum at its own speed (src/leslietile.cc);
//   - the choir, a row of singers, each mouth as open as it sings (src/choirtile.cc).
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "heldhands.h"
#include "tilesolid.h"
#include "videocanvas.h"

namespace pajupilli {

class HeldTile {
 public:
  virtual ~HeldTile() = default;
  virtual void drawStill(video::Canvas&) const {}
  virtual void draw(video::Canvas& cv, double t) const = 0;
  const std::string& name() const { return part_.name; }

 protected:
  explicit HeldTile(HeldPart part) : part_(std::move(part)) {}
  // The pose at t, between two frames; the frame at or after t.
  LapPose poseAt(double t) const;
  size_t frameAt(double t) const;
  float value(double t, size_t k) const;  // (HeldFrame::v[k], between two frames)
  // The strokes about t: the last one's age and the next one's coming (s; large: none), its index (-1: none yet).
  struct Beat { int last; float since, until, gap; };
  Beat beat(double t) const;
  // How far a hand or a stick is lifted: 0 at a stroke, 1 well between two.
  static float lifted(const Beat& b, float up = 0.10f);
  HeldPart part_;
};

bool heldTileFits(const std::string& name);
float heldTileAspect(const HeldPart& part);
std::string heldTileLabel(const HeldPart& part);  // (a soloist's: the voice, HeldPart::label)
int heldTileFamily(const std::string& name);  // (the square it stands in: keysvideo.cc's; 0 woodwinds .. 5 voices)
std::unique_ptr<HeldTile> makeHeldTile(HeldPart part, float x, float y, float w, float h);
std::unique_ptr<HeldTile> makeHandTile(HeldPart part, float x, float y, float w, float h);
std::unique_ptr<HeldTile> makeBellTile(HeldPart part, float x, float y, float w, float h);
std::unique_ptr<HeldTile> makeBellowsTile(HeldPart part, float x, float y, float w, float h);
std::unique_ptr<HeldTile> makeZitherTile(HeldPart part, float x, float y, float w, float h);
std::unique_ptr<HeldTile> makeBlownTile(HeldPart part, float x, float y, float w, float h);
std::unique_ptr<HeldTile> makeSoloTile(HeldPart part, float x, float y, float w, float h);
std::unique_ptr<HeldTile> makeSceneTile(HeldPart part, float x, float y, float w, float h);
std::unique_ptr<HeldTile> makePipesTile(HeldPart part, float x, float y, float w, float h);
std::unique_ptr<HeldTile> makeLeslieTile(HeldPart part, float x, float y, float w, float h);
std::unique_ptr<HeldTile> makeChoirTile(HeldPart part, float x, float y, float w, float h);

}  // namespace pajupilli
