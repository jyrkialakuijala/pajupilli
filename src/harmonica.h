// The chromatic harmonica (General MIDI 23, -inst harmonica; research/harmonica.md §10): a 16-hole
// C chromatic, C3..D7 (MIDI 48..98), solo tuning, 64 reeds (src/freereed.h), A = 440.
//
// One player, one breath: the lungs (a signed pressure: + blow, - draw) feed the vocal tract (one
// Helmholtz mode: its inertance and the mouth's volume), the mouth feeds every hole under the lips
// in parallel, each hole's chamber its blow and draw reed, and the chambers sound into the cupped
// hands (a second Helmholtz cavity whose opening radiates). So a chord takes more air and every
// reed of it gets a little less; a bend (the tract tuned just above the wanted pitch) moves every
// note of a chord; the hands colour all of it.
//
//   - One breath direction at a time: only the reeds of the breath's direction are ever driven
//     (the invariant; PJ_HARP_CHECK=1 counts violations). A chord asking for blow and draw notes
//     sounds the side with the higher average velocity (a bonus for more notes; the lungs' fill
//     favours drawing when they run empty, blowing when full); the other side is silent.
//   - The slide is one bar: pressed, it travels over ~30 ms (back on its spring in ~15), the
//     natural row's holes closing as the sharp row's open, both partly open midway.
//   - The tongue blocks every hole under the lips but the notes' (tongue blocking: the player's
//     usual technique for chords, and clean single notes).
//   - The hands: cupped while playing; opened at a phrase's end and now and then on a long note,
//     closed again at the next note; CC1 (and the player's habit on long notes) flutters them
//     (the hand tremolo, ~6.5 Hz).
//   - Pitch bend down: the tract tuned above the bent pitch, the breath harder; up: a few cents,
//     the breath softer.
#pragma once

#include <cmath>
#include <vector>

#include "freereed.h"
#include "heldhands.h"
#include "performer.h"
#include "rng.h"
#include "tube.h"
#include "vibwheel.h"

namespace pajupilli {

bool harmonicaInstrument(const Instrument& inst);  // -inst harmonica, blues-harmonica
bool bluesHarmonicaInstrument(const Instrument& inst);  // -inst blues-harmonica

class HarmonicaModel : public Tube {
 public:
  // For blues-harmonica, the default 10-hole Richter harp key is chosen in second position (cross harp) from
  // SongClock::get().tonic when set (folded into -5..+6, G3..F#4), overridden by PJ_HARP_KEY when set.
  explicit HarmonicaModel(const Instrument& inst);
  ~HarmonicaModel() override;
  static constexpr int kHoles = 16;
  static constexpr int kDiatonicHoles = 10;
  static constexpr int kLo = 48, kHi = 98;
  // The note of hole h (0..15), slide row (0 out, 1 in), direction (0 blow, 1 draw).
  static int noteOf(int h, int row, int dir);
  // 10-hole Richter diatonic layout (h 0..9, dir 0 blow / 1 draw) shifted by keyShift semitones (0 = C harp).
  static int diatonicNoteOf(int h, int dir, int keyShift = 0);
  // Maximum downward bend (semitones) physically reachable on hole h, direction dir (Richter diatonic or valved chromatic).
  double maxBendSt(int h, int dir) const;
  bool diatonic() const { return diatonic_; }
  int holesCount() const { return diatonic_ ? kDiatonicHoles : kHoles; }
  int keyShift() const { return keyShift_; }
  int noteFor(int h, int row, int dir) const { return diatonic_ ? diatonicNoteOf(h, dir, keyShift_) : noteOf(h, row, dir); }
  // Switch into/out of 10-hole Richter diatonic mode (e.g. second position in a blues file, OrchestraReview Keyboards #11).
  // When on == true, PJ_HARP_KEY overrides keyShift if set; when on == false, keyShift is ignored (chromatic C).
  void setDiatonic(bool on, int keyShift = 0);

  // The player's controls.
  void setBreath(double pa) {  // the lungs' target (Pa, signed: + blow)
    // From silence the breath starts the way it is wanted (nothing to turn round).
    // (Called every block: once a breath is turning round, it finishes its turn in step(), the
    // chest's pause included; PJ_HARP_REVFIX 0: the pause skipped, as before 2026-12-04.)
    const int want = pa > 0 ? 0 : 1;
    if (revFix() && pa != 0 && want != dir_ && std::fabs(pL_) >= 20) turning_ = true;
    if (!turning_ && std::fabs(pL_) < 20 && pa != 0) { dir_ = want; holdGap_ = 0; }
    breathP_ = pa;
  }
  static bool revFix();
  void setBreathTau(double s) { breathTau_ = s; } // how fast the breath gets there
  // A breath turned round: how fast it dies (s) and how long the chest pauses (s).
  void setReversal(double decay, double pause) { revDecay_ = decay; revPause_ = pause; }
  void setSlide(bool in) { slideIn_ = in; }
  void setLips(int h, double open, double tau);   // a hole uncovered (1) or blocked (0)
  void setTract(double hz, double q) { tractHz_ = hz; tractQ_ = q; }
  void setThroat(double x) { throat_ = x; }  // the throat's vibrato: the lungs' pressure x (1 + x), past the breath's own lag
  void setBark(double b) { barkDrive_ = std::clamp(b, 0.0, 1.0); }  // ff reed-slot nonlinear edge (PJ_HARP_FF_BARK)
  void setHands(double a, double tau) { handTarget_ = a; handTau_ = tau; }  // the opening's radius (m)
  void setCupBase(double a) { cupBase_ = a; }  // the note's cupped opening: the hands turned out only past it
  // The cupped hands' opening for a note (m): wider for the top notes, so the hands' resonance stays
  // over the note (research/harmonica.md 5.1: players open the cup more for higher notes).
  static double cupFor(double hz);
  void setTremolo(double depth, double hz) { tremDepth_ = depth; tremHz_ = hz; }
  // The player's ear on the lead note: the reed (hole, row, dir) whose pitch it follows, and the
  // pitch it hears (Hz; 0: not sounding).
  void setEar(int h, int row, int dir) {
    if (h < 0 || h >= holesCount() || (dir != 0 && dir != 1) || (!diatonic_ && (row != 0 && row != 1))) {
      earReed_ = -1;
      return;
    }
    const int idx = diatonic_ ? (h * 2 + dir) : ((h * 2 + row) * 2 + dir);
    earReed_ = idx >= 0 && idx < int(reeds_.size()) ? idx : -1;
  }
  double heardHz() const { return earPeriod_ > 0 && earAge_ < 3 * earPeriod_ ? fs2_ / earPeriod_ : 0; }
  void noteViolation() { ++violations_; }
  int breathDir() const { return dir_; }          // the breath's direction now (0 blow, 1 draw)
  double breath() const { return pL_; }
  double lungFill() const { return lung_; }       // 0 empty .. 1 full
  // Breathing through the nose between notes: the lungs towards `to` at `rate` L/s (PJ_HARP_NOSE:
  // x the rate, 0: never, as before 2026-12-03, when the lungs filled or emptied only by playing).
  void nose(double dt, double to, double rate);
  double hands() const { return handA_; }
  double lips(int h) const { return lip_[h]; }  // (a hole open under the lips, 0 .. 1)
  double slide() const { return slide_; }
  bool asleep() const;
  long violations() const { return violations_; }
  double testResponse() const override { return last_; }
  void resetAir() override;
  // Each harmonica its own breath noise, by its voice (before 2026-12-05 every harmonica drew one literal's
  // noise, two at once the same at the same moments; PJ_HARP_NOISESEED 0: so).
  void seed(unsigned s) override;

 private:
  struct Reed {
    FreeReed r;
    int hole, row, dir;
  };
  void controlStep() override {}
  float sample() override;
  float step();                     // one sample at 2x
  void buildReeds();
  double calibrate(int i);          // the speaking pitch of reed i, alone, at mezzo-forte
  void refreshActive();
  std::vector<Reed> reeds_;         // index ((h * 2 + row) * 2 + dir), or (h * 2 + dir) when diatonic_
  std::vector<int> active_;
  bool diatonic_ = false;
  int keyShift_ = 0;                // Richter harp key offset in semitones (0 = C, -3 = A, +2 = D, ...)
  bool bullet_ = false;             // cupped bullet-mic + tweed amp overdrive (PJ_HARP_BULLET)
  double barkDrive_ = 0;            // ff reed-slot edge (PJ_HARP_FF_BARK)
  double bHpX1_ = 0, bHpX2_ = 0, bHpY1_ = 0, bHpY2_ = 0;
  double bPkX1_ = 0, bPkX2_ = 0, bPkY1_ = 0, bPkY2_ = 0;
  double bLp_ = 0, bDcX_ = 0, bDcY_ = 0;
  double bHpB0_ = 1, bHpB1_ = 0, bHpB2_ = 0, bHpA1_ = 0, bHpA2_ = 0;
  double bPkB0_ = 1, bPkB1_ = 0, bPkB2_ = 0, bPkA1_ = 0, bPkA2_ = 0;
  double bLpA_ = 1, bDcA_ = 0.997;
  double fs2_, dt_;
  // The breath and the tract.
  double throat_ = 0;
  double breathP_ = 0, breathTau_ = 0.03, pL_ = 0, holdGap_ = 0, revDecay_ = 0.012, revPause_ = 0.03;
  int dir_ = 0;
  bool turning_ = false;
  double tractHz_ = 500, tractQ_ = 3, ut_ = 0, pm_ = 0, ct_, ctNow_ = 1;
  double lung_ = 0.5;
  // The lips and the slide.
  double lip_[kHoles] = {}, lipTarget_[kHoles] = {}, lipTau_[kHoles] = {};
  bool slideIn_ = false;
  double slide_ = 0;
  // The hands.
  double handA_ = 0.01, handTarget_ = 0.01, cupBase_ = 0.012, handTau_ = 0.1, ph_ = 0, uo_ = 0, ch_;
  double tremDepth_ = 0, tremHz_ = 6.5, tremPh_ = 0, tremWander_ = 0;
  double prevUo_ = 0, prevUm_ = 0, pressLp_ = 0;
  // The breath's noise: the air's turbulence in the slots and past the lips, a flow of its own
  // (the mean flow x a band of noise), radiated with the rest; its own generator.
  double uMean_ = 0, nHp_ = 0, nLp1_ = 0, nLp2_ = 0, prevUn_ = 0;
  Rng noise_{streamSeed(Stream::kHarmonicaNoise, 0)};
  int earReed_ = -1;
  double earMean_ = 0, earPrev_ = 0, earPeriod_ = 0, earAge_ = 1e9;
  Rng rng_{streamSeed(Stream::kHarmonicaReeds)};
  long violations_ = 0;
  int refreshCount_ = 0;
  double swingMax_[2] = {0, 0};
  int swingN_ = 0;  // samples since the active reeds were last looked at
  bool check_ = false;
  float last_ = 0;
  HalfBand down_;
};

class HarmonicaPlayer : public Performer, public HeldHands {
 public:
  bool heldNow(std::vector<float>* v) const override {  // (-out_mp4)
    *v = {float(m_.holesCount()), float(m_.breath()), float(m_.hands()), float(m_.slide())};
    for (int h = 0; h < m_.holesCount(); ++h) v->push_back(float(m_.lips(h)));
    return true;
  }
  explicit HarmonicaPlayer(HarmonicaModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool) override {}
  void seed(unsigned s) override { rng_.reseed(streamSeed(Stream::kHarmonicaPlayer, s)); }
  void setAccompaniment(double busy) override { busy_ += 0.01 * (busy - busy_); }
  void setBlues(bool on, int keyShift = 0);
  // CC 2, a breath controller: the breath itself in place of the keys' velocity, from the first one on, up to a
  // little past velocity 127's (the cap, PJ_HARP_PCAP, holding it under what the reeds stand). PJ_HARP_CC2 0: not
  // taken, as before 2026-12-05.
  bool breathController(double x) override;

 private:
  struct Held { int midi, vel; double at; int body = 0; };  // (body: bodyNext's, its accent the attack's; 0: as vel)
  struct Place { int hole, row, dir; double bendSt = 0; };  // bendSt <= 0: automatic hole bend for diatonic blue/missing notes
  void decide(bool attack);
  void applyBreath();
  double bendDownNow() const;
  double cupNow() const;
  double pressure(int vel) const;
  HarmonicaModel& m_;
  std::vector<Held> held_;
  std::vector<std::pair<int, Place>> sounding_;  // the notes that sound, and where
  int dir_ = 0, row_ = 0, hole_ = 4;
  int vel_ = 80;
  bool breathing_ = false, tongued_ = false;
  double offAt_ = -1e9, onAt_ = -1e9, noteOnAt_ = -1e9;
  double startAt_ = -1e9;  // (a note from silence began: its onset's breath, applyBreath)
  double scoop_ = 0;           // the attack's bend (semitones, decaying)
  double tractCorr_ = 0.04;    // the tract's tuning above the bent pitch (log), set by ear
  double handOpenAt_ = -1;     // when the hands open on this note (s after its start; -1: not)
  bool handsOpen_ = false, endBreath_ = false;
  double busy_ = 0;            // the other parts in the harmonica's register (-play)
  double breathLevel_ = -1;    // (CC 2, 0..1; < 0: none sent)
  double habitTrem_ = 0;       // the player's own hand tremolo on this long note
  // The throat's vibrato (the director's cue, -play): its phase, this note's rate and depth
  // factors and its coming in; vib_ its value now (-1..1 x depth), read by the breath and the tract.
  double vibPh_ = 0, vibRateK_ = 1, vib_ = 0;
  WheelBloom bloom_;
  Rng rng_{streamSeed(Stream::kHarmonicaPlayer, 0)};
  double urand() { return rng_.unit(); }
};

}  // namespace pajupilli
