// The chromatic percussion as instruments (-inst celesta, glockenspiel,
// marimba, xylophone, tubular-bells, music-box): the engine (bars.h) behind
// the Tube and Performer interfaces, as the piano is. One voice is the whole
// instrument.
#pragma once

#include <algorithm>
#include <vector>

#include "band.h"
#include "bars.h"
#include "bellmoves.h"
#include "performer.h"
#include "rng.h"
#include "struckhands.h"
#include "tube.h"

namespace pajupilli {

bool barInstrument(const Instrument& inst);

class BarsModel : public Tube {
 public:
  explicit BarsModel(const Instrument& inst);
  Bars& bars() { return bars_; }
  double testResponse() const override { return last_; }
  const float* takeSide(int n) override {
    sideOut_.assign(n, 0.0f);
    const int have = int(side_.size()), m = std::min(n, have);
    std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
    side_.clear();
    return sideOut_.data();
  }
  void seed(unsigned s) override;
  void resetAir() override;
  // The church bells each at its own place (src/bellmoves.h), the rest of the sound at the middle: the last part.
  void placeBells(const BellSeats& seats);
  int parts() const override { return partPlace_.empty() ? Tube::parts() : int(partPlace_.size()) / 3; }
  const float* partPlaces() const override { return partPlace_.empty() ? Tube::partPlaces() : partPlace_.data(); }
  const float* partLobes() const override { return partLobe_.empty() ? Tube::partLobes() : partLobe_.data(); }
  const float* takePart(int n, int j) override;

 private:
  static std::shared_ptr<const BarDesign> designOf(const Instrument& inst);
  void controlStep() override {}
  float sample() override;
  Bars bars_;
  float last_ = 0;
  std::vector<float> side_, sideOut_;
  std::vector<float> partPlace_, partLobe_, partOut_;
  std::vector<std::vector<float>> part_;
};

// The player. A key is a stroke: its velocity the mallet's (or hammer's)
// speed, between the design's softest and hardest. Where the instrument has
// dampers (the celesta), the key lifts its damper and letting it go drops it,
// unless the pedal is down, which lifts them all; the others ring on. The
// keys are at sounding pitch; notes outside the instrument's compass are
// folded in by octaves.
// A mallet with two faces (the tubular bells' rawhide and wood, their cast bells' padded
// face and iron): the loud strokes with the hard one, the soft with the soft, turned only
// when there is time between the strokes (research/tubular_bells.md 4.3). The tubular bells
// tune each stroke by ear (jyrki-spectral, 9): a key not ringing is set where its own
// partials meet the band's, within PJ_BELLS_TUNE_LIM cents (15); PJ_BELLS_TUNING=tet12: not.
class BarsPlayer : public Performer, public StrikingHands {
 public:
  explicit BarsPlayer(BarsModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool h) override;
  void seed(unsigned s) override;
  void setBand(const SoundingSet* band, int self) override { band_ = band; self_ = self; }
  double tuning(int key) const override { return cents_[key & 127]; }
  bool struckShape(StruckShape* s) const override;
  void struckNow(StruckFrame* f) const override;
  int lowest() const { return m_.bars().lowMidi(); }
  // The tubular bells: the director says this key's next release is a stop (a clashing harmony
  // comes): the felt fully down at once, not the half pedal's slow dying out.
  // An orchestra's chimes: C3 .. B3 written for the tubes an octave up (keyOf), not for church bells.
  void setChimes(bool on) { chimes_ = on; }
  void stopNext(int midi) { stop_[playedOn_[midi & 127] >= 0 ? playedOn_[midi & 127] : keyOf(midi)] = true; }

 private:
  int keyOf(int midi) const;
  int faceFor(int velocity);
  void stroke(int key, int velocity, double scale, double t);
  void rollStep(double t);
  double pull(int key, int midi, double* weight) const;
  BarsModel& m_;
  bool down_[Bars::kMaxKeys] = {};
  int held_[Bars::kMaxKeys] = {};  // (the MIDI keys down on each bar: two an octave apart can share one)
  int playedOn_[128];              // (the bar each MIDI key struck, -1: up)
  bool stop_[Bars::kMaxKeys] = {};
  bool chimes_ = false;
  const SoundingSet* band_ = nullptr;
  int self_ = -1;
  double cents_[128] = {};
  double clock_ = 0, lastStroke_ = -1e9;
  int face_ = 0;
  // A roll (the marimba's, the xylophone's): a note the director says is long, struck again and
  // again by the two hands in turn while it is held; a chord's notes shared by the hands.
  int rollKeys_[4] = {}, nRoll_ = 0, rollVel_ = 0, hand_ = 0;
  double rollNext_ = 0, rollUntil_ = 0, rollRate_ = 10, rollStart_ = -1e9;
  bool rollEnds_ = false;  // the roll on a phrase's last note: slowing out, its last stroke left to ring
  Rng rng_{0xba7501ULL};
};

}  // namespace pajupilli
