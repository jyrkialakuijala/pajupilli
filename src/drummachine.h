// The drum machines (research/drums.md 4.4; weaknesses.md 13.2): three instruments that each play
// many General MIDI drum keys themselves, as perc-extras does, for the GS / GM2 drum sets the
// acoustic kits cannot stand in for.
//
// -inst analog-kit: the analog drum machine of the TR-808 family (GS "TR-808" set, program 25;
// GM2 "Analog" set), its voice circuits modelled block by block after the published analyses
// (Werner, Abel & Smith, DAFx 2014 bass drum, ICMC 2014 cymbal, AES 2014 cowbell; the service
// notes): a 1-ms trigger pulse whose height is the accent (4 .. 14 V), pulse shapers (RC
// differentiators clipped by a diode), bridged-T resonators (two-pole band-passes) rung by the
// pulse, envelope generators as diode-charged RC discharges, six Schmitt-trigger square
// oscillators through band-passes for the metal, a noise transistor for the snare's snappy, the
// clap and the maracas. Each key is one circuit that a new trigger rings again, as on the machine.
//   35 bass drum, decay long   36 bass drum              37 rim shot     38 snare
//   39 hand clap               40 snare, tone and snappy up
//   41 43 low toms  45 47 mid toms  48 50 high toms (each the lower first)
//   42 closed hat (chokes 46)  44 closed hat, the pedal's   46 open hat   49 cymbal
//   56 cowbell   62 63 64 congas high, mid, low   70 maracas   75 claves
//
// -inst electronic-kit: the GS "Electronic" set (program 24): the mid-80s machines that are part
// analog, part digital: a kick whose VCO (a triangle core shaped toward a sine) falls from three
// times its pitch, with an attack click; the hexagonal pads' synth toms (a VCO swept down by an RC
// envelope, plus noise through a VCF); a snare of a VCO and swept, filtered noise; the same snare
// through a small room's reverb shut by a gate; the reversed cymbal.
//   36 kick   38 snare   40 gated snare   41 43 45 47 48 50 toms, low to high   52 reverse cymbal
//
// -inst tr-909: the analog machine's keys, voiced toward a TR-909's: not a model of one. The circuits are the 808's with
// other numbers (the kicks, the snares, the toms, the rim shot and the hats: higher, shorter, brighter; the clap, the
// cymbal, the cowbell, the congas, the maracas and the claves the 808's as they are). A 909's own kick is a swept oscillator
// and its hats and cymbals are recordings read from memory. Its keys have the 808's gains (analogGain), not fitted again.
// Played for program 26 (what GS calls Dance, its nearest to the 909's set here); GS's own TR-909 set is 30, its Techno 11.
//
// The keys not listed are the Standard kit's (the GS sets' fall-back): drumMachineKey().
//
// Velocity is the machine's accent: the trigger's height into the circuits (a hard kick bends
// higher: the bridged-T's transistor conducts on deeper swings) and, as a level, the rest of
// General MIDI's curve. Note-offs change nothing. PJ_DM_OUT: the output x this (1).
#pragma once

#include <array>
#include <memory>
#include <vector>

#include "performer.h"
#include "rng.h"
#include "tube.h"

namespace pajupilli {

bool analogKit(const Instrument& inst);      // -inst analog-kit (GS TR-808, program 25)
bool tr909Kit(const Instrument& inst);       // -inst tr-909 (its 808 voicing, program 26 and GS's TR-909, 30)
bool electronicKit(const Instrument& inst);  // -inst electronic-kit (GS Electronic, program 24)
bool drumMachine(const Instrument& inst);    // any drum machine
// Whether the kit (analog: true; electronic: false) has a sound of its own on this GM key.
bool drumMachineKey(bool analog, int key);

class DrumMachineModel : public Tube {
 public:
  explicit DrumMachineModel(const Instrument& inst);
  ~DrumMachineModel() override;
  // A stroke on a GM key; v: 0 .. 1 (the velocity / 127), over 1 (to 1.15) for an accent driven past the full trigger
  // (DrumMachinePlayer::noteOn, PJ_DM_ACCENT_TOP, 1.07). Keys the kit lacks: nothing.
  void hit(int key, double v);
  void setKnobs(double decayMul, double tuneMul, double toneMul);
  void tuneKey(int key, double mul);  // (one key's circuit, x its pitch: a file's NRPN 18h)
  void seed(unsigned s) override;  // (the noise source, by the voice)
  bool asleep() const;
  double testResponse() const override { return last_; }
  void resetAir() override;

  // (the circuits' shared parts, for them)
  struct Shared;
  struct Circuit;

 private:
  void controlStep() override {}
  float sample() override;
  bool analog_;
  std::unique_ptr<Shared> sh_;
  std::vector<std::unique_ptr<Circuit>> c_;  // by key - 35 (nullptr: none)
  std::vector<Circuit*> awake_;
  double decayMul_ = 1, tuneMul_ = 1, toneMul_ = 1;
  float last_ = 0, out_ = 1;
  unsigned tick_ = 0;
  // (drift(): the kit's common wander, and each key's four)
  struct Wander { double x[4] = {}; long long at = -1; };
  void drift(int key, Circuit& c);
  long long clock_ = 0;
  Wander kitWander_;
  std::array<std::array<Wander, 4>, 53> wander_;
  Rng driftRng_{streamSeed(Stream::kPadDrift)};
};

class DrumMachinePlayer : public Performer {
 public:
  explicit DrumMachinePlayer(DrumMachineModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int) override {}
  void render(float* out, int n) override;
  void setHold(bool) override {}
  void seed(unsigned) override {}
  // CC 72, 75 the decay, 74 the tone; live K1 .. K3 the decay, the tone, the pitch: of the circuits that take them,
  // the 808's and the 909's two kicks (all three), their toms and congas and the electronic kit's kick and toms (the decay and
  // the pitch). A key's own tuning by NRPN 18h, the key (GS, XG: 64 its own pitch, a semitone a step; PJ_DM_KEYTUNE 0: not read).
  void soundController(int cc, double value) override;
  bool setKnob(int k, double x) override;

 private:
  DrumMachineModel& m_;
  double decayMul_ = 1, tuneMul_ = 1, toneMul_ = 1;
  int nrpnMsb_ = -1, nrpnLsb_ = -1;
};

}  // namespace pajupilli
