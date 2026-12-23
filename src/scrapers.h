// The scraped, rubbed, rattled and blown percussion of General MIDI's drum
// keys (research/scrapers_friction.md):
//
//   - guiro (73 short, 74 long): a stick tip dragged over notches; it climbs
//     each notch and drops onto the next, a train of impacts at the stroke's
//     speed over the notch spacing, into the gourd's cavity and shell.
//   - cuica (78 mute, 79 open): a bamboo stick tied to the head's centre,
//     rubbed with a damp cloth: stick-slip (as a bow) against the head's
//     modes at its centre; the thumb outside presses the pitch up.
//   - vibraslap (58): the wire swings the box, the loose pins inside rattle
//     against its walls while the swing dies.
//   - pea-whistle (71 short, 72 long): a pea whistle, the jet driving a small
//     cavity, the pea trilling it.
//
//   - charrasca (its own keys, not General MIDI's: 73 down, 74 up, 75 down winding down, 76 the long one): a
//     fork drawn over a notched metal tube.
//
// Each is its own instrument (one object living through the song; a new
// stroke takes the stick, cloth or breath where it is).
#pragma once

#include <algorithm>

#include <cstdint>
#include <vector>

#include "performer.h"
#include "rng.h"
#include "tube.h"

namespace pajupilli {

// The charrasca's size for the piece, in semitones of its modes (src/midifile.cc; 0: as recorded), read as it is made;
// the middle of its ring's two strongest modes (Hz), as recorded.
double& charrascaTune();
constexpr double kCharrascaRing = 3108;

bool scraper(const Instrument& inst);  // -inst guiro, charrasca, cuica, vibraslap, pea-whistle
// The guiro stroke's top mean speed (m/s; the long stroke's PJ_GUIRO_VCAP, the short one's PJ_GUIRO_VCAPSHORT; 0:
// none): the player's and the drum calibration's.
double guiroSpeedCap(bool lng);

// A resonance as a decaying rotation (complex state), driven by a force or
// pressure each sample; its output is the imaginary part.
struct Ring {
  float re = 0, im = 0, cr = 1, ci = 0, g = 0;
  void set(double fs, double hz, double q, double gain);
  float step(float in) {
    const float r = re * cr - im * ci + in, i = re * ci + im * cr;
    re = r;
    im = i;
    return g * im;
  }
};

class ScraperModel : public Tube {
 public:
  enum class Kind { kGuiro, kCuica, kVibraslap, kWhistle, kCharrasca };
  explicit ScraperModel(const Instrument& inst);
  Kind kind() const { return kind_; }
  // The guiro: a stroke of length len (m) over dur (s), pressing with press
  // (N), each the other way. Strokes go in pairs over the lower notches, then
  // the upper ones (low-low, high-high); connected: the stick stays on the
  // notches between strokes and the next starts where it is (soft playing),
  // else it is lifted and set down again at the stroke's start.
  void scrape(double len, double dur, double press, bool connected = false);
  // The charrasca: its stroke (0 down, 1 long, 2 up, 3 down winding down), the press (N), the speed (x), the blow (x).
  void rake(int stroke, double press, double speed, double force, double soft = 1);
  // The cuica: the cloth's stroke, peak speed (m/s), grip (N), duration (s),
  // the thumb's pitch ratio at the start and the end, extra damping (x).
  void rub(double speed, double grip, double dur, double thumb0, double thumb1, double damp);
  // Real-time thumb tension bend multiplier on the cuica (pitch wheel / aftertouch; 1 = unbent).
  void setThumbBend(double mul) { thumbBend_ = std::clamp(mul, 0.5, 2.5); }
  // The vibraslap: the slap's speed (m/s).
  void slap(double speed);
  // The whistle: the breath (0 .. 1) for dur (s).
  void blow(double breath, double dur);
  // The breath let go: the whistle ends now, but not before `least` s from its start.
  void unblow(double least) { if (wt_ < wDur_) wDur_ = std::min(wDur_, std::max(wt_, least)); }  // (never longer than it was to be)
  bool asleep() const { return asleep_; }
  double testResponse() const override { return last_; }
  void resetAir() override;
  // (each voice its own stream for what the model draws as it plays: the pins' blows, the whistle's breath)
  void seed(unsigned s) override {
    Tube::seed(s);
    rng_.reseed(streamSeed(Stream::kScraperModel, uint64_t(kind_), 1, s));
  }
  // Measurements (tests): impacts so far (guiro, vibraslap, charrasca), the cuica's
  // head pitch ratio now, the whistle's pea rate.
  int impacts() const { return impacts_; }
  double thumb() const { return thumb_; }
  double peaRate() const { return peaRate_; }
  int resets() const { return resets_; }  // (its state run away and reset)

 private:
  void controlStep() override {}
  float sample() override;
  float guiro();
  float charrasca();
  float cuica();
  float vibraslap();
  float whistle();
  double ur();  // 0 .. 1
  Kind kind_;
  double dt_;
  Rng rng_{7771u};
  bool asleep_ = true;
  int quiet_ = 0, impacts_ = 0;
  float last_ = 0;

  // Guiro: the stroke (x along the notches, its time), the tip (height y,
  // speed), the hand's press; the body.
  double gx_ = 0, gt_ = 0, gDur_ = 0, gLen_ = 0, gDir_ = 1, gPress_ = 0;
  double gy_ = 0, gvy_ = 0, gHand_ = 0;
  bool gOn_ = false, gTouch_ = false;
  std::vector<Ring> gBody_;
  Ring gClick_;
  float gLastF_ = 0;
  // Each notch's own ring (the gourd's wall under it: higher towards the
  // narrow top), a few rings taken in turn as the tip drops onto notches.
  std::vector<double> gNotchHz_;
  Ring gRidge_[4];
  int gRing_ = 0, gNotch_ = -1, gCount_ = 0;
  bool gConnected_ = false;

  // Charrasca: a steel tube's fine notches, a wire fork's tines (each its height, speed, contact).
  static constexpr int kTines = 3;
  double ty_[kTines] = {}, tv_[kTines] = {}, tOff_[kTines] = {}, tPress_[kTines] = {}, tLate_[kTines] = {}, tLand_[kTines] = {};
  int chKind_ = 0;
  bool tTouch_[kTines] = {};
  std::vector<Ring> mBody_;
  float mLast_ = 0;

  // Cuica: the head's (0,n) modes at its centre (displacement, speed), their
  // pitch now (the thumb), the cloth.
  static constexpr int kHead = 6;
  double hx_[kHead] = {}, hv_[kHead] = {}, hw0_[kHead] = {}, hm_[kHead] = {}, hg_[kHead] = {}, hvol_[kHead] = {};
  double thumb_ = 1, thumb0_ = 1, thumb1_ = 1, thumbBend_ = 1, cDamp_ = 1;
  double ct_ = 0, cDur_ = 0, cSpeed_ = 0, cGrip_ = 0;
  bool cOn_ = false;
  double prevA_ = 0;

  // Vibraslap: the wire and box's swing; the pins (position in the box,
  // speed, gap, mass); the box's wood and the pins' ring.
  double sx_ = 0, sv_ = 0;
  static constexpr int kPins = 6;
  double px_[kPins] = {}, pv_[kPins] = {}, pGap_[kPins] = {}, pM_[kPins] = {};
  std::vector<Ring> sBox_, sPin_;
  Ring sPinEach_[kPins][3];  // per-pin detuned metallic resonators (PJ_VIBRASLAP_PINS)

  void sayReset();
  int resets_ = 0;
  bool gRest_ = false;  // (the stick left on the notches after a joined stroke)
  double gHeld_ = 0;    // (... and the press it is held with, as heard)
  // Whistle: the cavity (pressure, its rate), the breath's envelope, the pea.
  double wp_ = 0, wq_ = 0, wBreath_ = 0, wTarget_ = 0, wt_ = 0, wDur_ = 0, peaPh_ = 0, peaRate_ = 30;
  Ring wNoise_;
};

// The player: the keys as General MIDI's. Velocity is the stroke's speed and
// press (guiro, charrasca), the cloth's speed and grip (cuica), the slap (vibraslap),
// the breath (whistle). Each stroke a little different (a hand).
class ScraperPlayer : public Performer {
 public:
  explicit ScraperPlayer(ScraperModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool h) override { hold_ = h; }
  void seed(unsigned s) override { rng_.reseed(familySeed((uint64_t(s) << 32) | 9157, Stream::kScraper, s)); }

 private:
  double ur();
  ScraperModel& m_;
  Rng rng_{9157u};
};

}  // namespace pajupilli
