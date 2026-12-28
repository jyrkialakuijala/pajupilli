// One electric bass, played with the fingers, a pick or the thumb: pajupilli's two-pickup bass (../src/ebass.h) with its amplifier, and
// three players who hand it to each other. Its strings' modes go up to 10 kHz, so that a pick's and a slap's brilliance is there.
#pragma once

#include <memory>

#include "../src/ebass.h"

namespace beatbox {

enum Hand { kFingers, kPick, kThumb, kHands };

class OneBass : public pajupilli::ElectricBassModel {
 public:
  explicit OneBass(const pajupilli::Instrument& in) : ElectricBassModel(in) {
    pajupilli::GuitarSpec g = bass().spec();
    g.topHz = 10000, g.lossByFrequency = true;
    bass() = pajupilli::Guitar(in.fs, g);
  }
};

class BassHands : public pajupilli::Performer {
 public:
  explicit BassHands(OneBass& m) : Performer(m), m_(m) {
    who_[kFingers].reset(new pajupilli::ElectricBassPlayer(m)), who_[kPick].reset(new pajupilli::PickBassPlayer(m)), who_[kThumb].reset(new pajupilli::SlapBassPlayer(m, 1));
  }
  void take(int hand) {  // another hand: the strings are muted as it comes, as by a player's own
    if (hand == now_) return;
    if (key_ >= 0) who_[now_]->noteOff(key_), key_ = -1;
    now_ = hand;
    for (int s = 0; s < 4; ++s) m_.bass().damp(s, 40);
  }
  int hand() const { return now_; }
  void noteOn(int midi, int velocity) override { who_[now_]->noteOn(midi, velocity), key_ = midi; }
  void noteOff(int midi) override { who_[now_]->noteOff(midi); if (midi == key_) key_ = -1; }
  void render(float* out, int n) override { who_[now_]->render(out, n); }
  void setHold(bool h) override { who_[now_]->setHold(h); }
  void seed(unsigned s) override { for (auto& w : who_) w->seed(s); }
  double latency() const override { return who_[now_]->latency(); }

 private:
  OneBass& m_;
  std::unique_ptr<pajupilli::Performer> who_[kHands];
  int now_ = kFingers, key_ = -1;
};

}  // namespace beatbox
