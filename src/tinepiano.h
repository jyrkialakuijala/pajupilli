// The tine electric piano (-inst electric-piano-1, General MIDI 5; research/tinepiano.md, the model plan
// in its section 12; research/electric_pianos.md section 3).
//
// Per key (A0 .. C8, the 88's harp; the 73's keys are E1 .. E7):
//   - The tine: a cantilever with its tuning spring, held as its modes: the first in two
//     polarisations (the hammer's, and a weak sideways one a fraction of a Hz apart: the slow
//     swirl), the second and third (5.8 .. 9 and 17.6 .. 28 x f0, the swaged tine's ratios by key)
//     dying in tens of ms. Lengths from the factory's cutting sheet, the strike point from the
//     manual's striking line, the fundamental's Q from Shear's measurements, the factory stretch.
//   - The tonebar: one mode at the bar's own frequency (Muenster & Pfeifle: far under the note),
//     lossy, driven by the tine's root and moving the whole tine with it: enslaved at the tine's
//     frequency, its own ring only in the attack.
//   - The hammer: a mass with a neoprene tip (Shore 30 / 50 / 70 / 90 by zone, a wrapped maple
//     core at the top), a Hunt-Crossley contact against the tine's place and speed at the strike
//     point as they are: a key struck again meets a moving tine (a choked or a sharper blow, by the
//     phase), and the bass tine's swing back can strike it twice.
//   - The damper: felt from below, engaged by the key's return (a few ms), its loss by register;
//     landing, it presses the tine a little off its rest (the felt's force against the tine's
//     stiffness: a small step through the pickup, the bass's the largest), lifting, lets it go. A
//     half-lifted pedal (CC 64 between 38 and 76) leaves the felts on the tines, lighter.
//   - The pickup: the flux through the coil a bell of the tine tip's height over the pole's edge,
//     Phi = [1 + ((x + delta) / w)^2]^-p, w the gap (+ ~1 mm), the sideways motion changing the gap;
//     the EMF its time derivative, analytic, on the full tip motion: soft notes nearly sines, hard
//     ones (the bass first) barking, the fundamental folding back, the bloom as a note decays.
//   - Each key its own: gap, offset, strike point, tuning, Q (seeded; PJ_TINEPIANO_WEAR scales the
//     spread from "factory fresh" to "road-worn").
//
// The electronics (one for the instrument): the harp (the coils in groups of three, 24 groups in
// series: R 1.4 kOhm, L 0.65 H, with the cable's capacitance) into its load; then
//   - a Suitcase: the Peterson preamp's input (27 kOhm: the harp's corner near 5 kHz),
//     its tone at the centre, the stereo vibrato (a square-wave oscillator lighting two lamps in
//     antiphase, each lamp's filament heating and cooling, each CdS cell following its light fast
//     and letting go slowly, shunting its channel), the power amplifier on its unregulated supply
//     (sagging under bass chords, clipping), and the 4 x 12 in cabinet; or
//   - a Stage (PJ_TINEPIANO_SUITCASE=0): the harp into its 10 kOhm volume pot, straight out (DI).
// What is recorded, one of five (the numbers are PJ_TINEPIANO_OUT's, the names the command line's), is the style's
// (research/electric_pianos.md 9; the director's reading), the first of these that fits:
//   jazz: 0 preamp, the Suitcase's preamp direct (the studio's way: its vibrato wide and clean, the low end whole, no hiss);
//   a small band or a ballad (rotaryRoom()): 4 leslie, a Stage into two rotary cabinets, heard in the room by its
//     microphones (PJ_ROTARY_MICS=close: their own close ones), no DI;
//   rock, funk and blues: 3 combo, a Stage into a clean valve 2 x 12 combo, miked, 70 %, its DI 30 % under it (the amp's
//     grit and air, the DI's weight and attack);
//   else (pop, R&B, soul): 0 preamp, the default.
// Only asked for: 1 suitcase, the whole of it with its power amplifier and 4 x 12 in; 2 di, a Stage straight in.
// A trace of mains hum through the harp's groups (PJ_TINEPIANO_HUM); in the Suitcase the
// unregulated supply's ripple at twice the mains, more under a heavy signal, and the vibrato's
// lamp driver ticking at each edge of its square wave.
// Not a tine piano's, but a file's: the pitch wheel bends the whole harp (General MIDI's 2
// semitones), as a stage piano does.
#pragma once

#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "guitaramp.h"
#include "rotary.h"

#include "performer.h"
#include "tube.h"

namespace pajupilli {

bool tinepiano(const Instrument& inst);  // -inst electric-piano-1

// The output the command line asked for (-inst electric-piano-1:leslie, -reinstrument
// grand-piano=electric-piano-1:leslie; -1: the style's), and its names: preamp (the Suitcase's
// preamp direct) 0, suitcase (the whole) 1, di (a Stage straight in) 2, combo (a Stage into the
// valve combo, its DI under it) 3, leslie (the two Leslies) 4; -1 for none of them.
int& tinePianoOut();
int tinePianoOutNamed(const std::string& w);

class TinePianoModel : public Tube {
 public:
  static constexpr int kLowest = 21, kKeys = 88;  // A0 .. C8
  explicit TinePianoModel(const Instrument& inst);
  // The hammer's speed at the tip (m/s).
  void strike(int key, double speed);
  void damp(int key, bool on, double press = 1);  // the damper on (key up, no pedal) or off; its felt's press (0..1: a half pedal)
  void setBend(double cents) { bend_ = std::exp2(cents / 1200); }
  void setVibrato(double rateHz, double depth) { vibRate_ = rateHz, vibDepth_ = depth; }
  void setRotaryFast(bool f) { if (out_ == 4) les_.setFast(f); }
  bool rotary() const { return out_ == 4; }
  bool asleep() const { return awake_ == 0; }
  const float* takeSide(int n) override;
  double testResponse() const override { return last_; }
  // The two Leslies in a room (output 4; PJ_ROTARY_MICS=close: their close microphones instead):
  // they bring their own early sound to the room's pair, as the organ's (src/rotary.h RotaryRoom).
  bool ownEarly() const override { return out_ == 4 && les_.roomMics(); }
  // (the voice's instance, src/voice.h: its Leslies' draws its own; Tube's streams as before)
  void seed(unsigned s) override { Tube::seed(s); les_.seed(s); if (amp_) amp_->seedVoice(s); }
  void takeEarly(int n, float* l, float* r, float g) override;
  void resetAir() override;

 private:
  void controlStep() override {}
  float sample() override;
  struct Mode {      // displacement at the tip = re; velocity at the tip = -w im
    double re = 0, im = 0;
    double c = 1, s = 0, d = 1;      // the step's rotation and decay
    double cs = 1, ss = 0, ds = 1;   // a substep's (the hammer's contact)
    double w = 0, phiS = 0, mass = 0;  // rad/s; the shape at the strike point (tip = 1); modal mass (kg)
    double w0 = 0, sigma = 0;          // (unbent; its decay rate, 1/s)
  };
  struct Key {
    int nm = 0;                 // modes kept (1 .. 3), vertical
    Mode m[3], side;            // side: mode 1's sideways polarisation
    Mode bar;                   // the tonebar's mode (its displacement moves the tine)
    double barDrive = 0;        // the tine root's force into the bar per m of tip displacement
    double sideShare = 0;       // the blow's share sideways
    double gap = 1e-3, w = 2e-3, delta = 1e-3, p = 1, sens = 1;
    double damp = 0, dampOn = 0;  // the damper's loss (1/s) when on; its engagement 0..1 now
    double dampTarget = 1;
    double felt = 0, feltX = 0;   // the felt's push at the tip when fully on (m); its push now
    double bent = 1;              // the bend its modes are turned at
    // the hammer
    bool hammer = false;
    double xh = 0, vh = 0, k = 0, alpha = 2.8, mu = 0.6, M = 0.011;
    int hammerT = 0;
    double contact = 0;  // (the blow's contact time, s)
    double action = 1;   // the key's lever: hammer speed per key speed
    bool awake = false;
    int quiet = 0;
  };
  void rotate(Mode& m, bool sub);
  void retune(Key& K, double bend);
  std::vector<Key> keys_;
  int awake_ = 0;
  double dt_;
  // electronics: what is recorded, 0 .. 4 (the table at the top of this file; PJ_TINEPIANO_OUT, under 0: the style's)
  int out_ = 0;
  LesliePair les_;
  double lesIn_ = 8;
  bool suitcase_ = true;
  std::unique_ptr<GuitarAmp> amp_;
  double ampIn_ = 1, ampOut_ = 1;
  double trim_ = 1;  // each output's level against the Suitcase's whole (measured: a chord, a line, a bass chord)
  double harpB_[3] = {}, harpA_[3] = {}, hx_[2] = {}, hy_[2] = {};
  double humPh_ = 0, humEps_[3] = {};
  double bend_ = 1;
  double dampStep_ = 0, tickDecay_ = 0;  // (the damper's 4 ms, a sample's step)
  double ripple_ = 0, tick_ = 0;   // (the supply's ripple's size now; the lamp driver's tick, decaying)
  bool vibLit_ = false;
  double vibRate_ = 4.5, vibDepth_ = 0.5, vibPh_ = 0;
  double lampT_[2] = {}, cell_[2] = {};
  double rail_ = 1, preHp_ = 0, preHpX_ = 0, treb_ = 0;
  struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    double run(double x) {
      const double y = b0 * x + z1;
      z1 = b1 * x - a1 * y + z2;
      z2 = b2 * x - a2 * y;
      return y;
    }
  };
  Biquad cab_[2][3];
  std::vector<float> side_, sideOut_;
  float last_ = 0;
};

// Velocity is the hammer's speed; the sustain pedal lifts the dampers (half way: they rest lighter).
// The vibrato: K3 its speed, K4 its intensity (live); the mod wheel (a Suitcase's: with the Leslies it
// switches their speed) and the channel pressure deepen it. The pitch wheel bends.
class TinePianoPlayer : public Performer {
 public:
  explicit TinePianoPlayer(TinePianoModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool h) override;
  void sustainPedal(int cc) override;
  void seed(unsigned) override {}
  bool setKnob(int k, double x) override;

 private:
  TinePianoModel& m_;
  bool keyDown_[128] = {};
  double rate_ = -1, depth_ = -1;
  double press_ = 1;  // (the dampers' press: 1 all down, less on a half pedal)
};

}  // namespace pajupilli
