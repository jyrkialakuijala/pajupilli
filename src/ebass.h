// The electric bass (-inst electric-bass; General MIDI program 34, "Electric Bass (finger)";
// research/bass_section.md): a two-pickup bass played fingerstyle. The electric guitar's model
// (guitar.h) with four strings and the bass's numbers:
//   - 34 in. (864 mm), 20 frets, standard EXL170 (45-65-80-100) roundwounds: tensions 155-216 N,
//     B from 3.5e-5 (G, measured) to ~2e-4 (E) (2.1-2.2). Each partial's loss from the string's
//     internal damping and the neck's support (Fleischer): the open E's fundamental rings ~20 s,
//     the partials die about in proportion to their frequency, 0.4-1 s at 8 kHz (Kemp). Modes to
//     5 kHz: 120 on the open E.
//   - The neck: its second bending mode near 150 Hz and the third near 290 (Fleischer): the
//     dead spot on the G string at the 5th-7th fret.
//   - Two J pickups (3.1): the neck one 156 mm from the saddle, the bridge one 55 mm ('70s
//     spacing); both full up: two coils in parallel, the scooped "both up" sound (the notch
//     near the open E's 8th harmonic). A coil 3.3 H, 7.4 kOhm, ~90 pF; 250 k pots (two volumes,
//     one tone), the cable 700 pF, into a 1 MOhm input: a resonance near 4.4 kHz, Q ~1.7 (3.3).
//   - What comes out (research/bass_amps.md 10.1, 13; src/guitaramp.h's "finger-stack"): the
//     pickups on a splitter into an active DI and the bass stack (0.9 MOhm between them), its 8x10
//     as physical speakers (src/bassspeaker.h) miked close, the two blended (lined up: the DI 80 %
//     in jazz, 20 % otherwise, bassDiShare), then an optical compressor at 3:1.
//     PJ_EBASS_DI=1: the DI alone, as it was (the coils into 1 MOhm, nothing after).
// The bassist: each note to a string and fret (low on the neck, open strings welcome, near the
// hand); the index and middle fingers in turn while notes come quickly, rest strokes between the
// pickups (~10 cm from the saddle, the brightness knob moves it), the string pushed along the
// body and a little into it; velocity the depth (0.4-5 mm). Every note is stopped when its key
// is let go (the fretting hand lifts, the plucking hand lies on it), and a new note on another
// string stops the last one even if its key is still down (a line is one voice), unless the two
// came together (a double stop); the strings not played are kept muted (no open string rings
// along). Pitch bend bends the last note's string.
//
// The pick bass (-inst pick-bass; GM 35, "Electric Bass (pick)"; research/pick_bass.md): the
// same strings and neck on a split-coil bass (src/bassspec.cc splitCoilBass(): one split coil,
// the E/A half 149 mm from the saddle, the D/G half 124 mm, 6.4 H, 10.5 kOhm; one volume, one
// tone; PJ_PBASS_FLATS=1 flatwounds), the same fretting hand (BassLinePlayer), a pick held by a
// hand instead of the fingers (PickBassPlayer, Guitar::pickContact), into an bass stack and its
// 8x10 with the DI, a FET compressor (guitaramp.h's "bass-stack").
#pragma once

#include <memory>
#include <vector>

#include "pluckhands.h"
#include "bassplan.h"
#include "basstune.h"
#include "guitar.h"
#include "guitaramp.h"
#include "performer.h"
#include "rng.h"
#include "tube.h"

namespace pajupilli {

bool electricBassInstrument(const Instrument& inst);  // the finger bass, the pick bass, the slap basses
bool pickBassInstrument(const Instrument& inst);
int slapBassInstrument(const Instrument& inst);  // 1: GM 37, 2: GM 38, 0: neither
GuitarSpec twoPickupBass();
double bassDiShare();
int bassChannel(bool pick);  // the bass stack's channel: 1 "Bright", 2 "Normal" (the bassist's)  // the DI's share of the record: 0.8 in jazz (the director's verdict), else 0.2
GuitarSpec splitCoilBass();
// The spec retuned (src/basstune.h; src/bassspec.cc): drop D's slack E, the five-string's B; stretch: the strings' tension
// modulated by their swing (GuitarSpec::stretch).
// tuneMm: the fundamental's swing (mm, at the middle) the player's own v80 stroke leaves, its attack over, which he tunes by.
GuitarSpec bassAtStart(const Instrument& inst, const GuitarSpec& spec, BassTuning* tuning);  // (spec, or retuned: its tuning to *tuning)
// The outer winding's ridges of a roundwound bass string (m apart): string -1 the low B, 0 E .. 3 G (src/bassspec.cc).
double bassWindingPitch(int string);
GuitarSpec bassRetuned(const GuitarSpec& spec, const BassTuning& t, bool stretch, double tuneMm);
double bassTuneMm(const Instrument& inst);
// Whether a bass so tuned has its strings' stretch (PJ_EBASS_STRETCH: -1, the default, on a retuned bass only, so a piece in
// standard tuning sounds as it was heard; 1 every electric bass; 0 none).
bool bassStretch(const BassTuning& t);
// What PJ_EBASS_TUNING (or PJ_EBASS_STRETCH=1) makes of an electric bass from the start (-inst too); standard otherwise.
BassTuning startBassTuning();

class ElectricBassModel : public Tube {
 public:
  explicit ElectricBassModel(const Instrument& inst);
  Guitar& bass() { return g_; }
  double testResponse() const override { return last_; }
  const float* takeSide(int n) override {
    sideOut_.assign(n, 0.0f);
    return sideOut_.data();
  }
  void resetAir() override;
  void seedVoice(unsigned s);
  // The strings retuned (src/basstune.h): the new set at rest; the player's hand counts from tuning().
  void setTuning(const BassTuning& t);
  const BassTuning& tuning() const { return tuning_; }

 private:
  void controlStep() override {}
  float sample() override;
  BassTuning tuning_;  // (before the strings, which are built by it)
  Guitar g_;
  unsigned voice_ = 0;
  int nanSeen_ = 0;  // g_.nanResets() already answered with a resetAir()
  float strings();   // g_.sample(), with the tests' kick in and a caught NaN answered
  // The amp, the DI and the compressor; or (PJ_EBASS_DI) the bare DI: the coils with their pots
  // and cable into 1 MOhm (a biquad). The level.
  std::unique_ptr<GuitarAmp> amp_;
  // The slap basses' onboard preamp (GM 38's active J: research/slap_bass_2.md 2.3): a bass and a
  // treble shelf on the buffered coils' EMF (0 dB: none).
  struct Shelf {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    double run(double x) {
      const double y = b0 * x + z1;
      z1 = b1 * x - a1 * y + z2;
      z2 = b2 * x - a2 * y;
      return y;
    }
  };
  Shelf shelf_[2];
  bool shelves_ = false;
  double b0_ = 1, b1_ = 0, b2_ = 0, a1_ = 0, a2_ = 0, z1_ = 0, z2_ = 0, out_ = 1;
  float last_ = 0;
  std::vector<float> sideOut_;
};

// The bassist's fretting hand and the rules of a bass line, the same whatever plucks: each note
// to a string and fret (low on the neck, open strings welcome, near the hand); a released note
// stopped; a new note on another string stops the last (one voice) unless the two came together
// (a double stop); the strings not played kept muted; pitch bend on the last note's string. What
// plucks is the player's own (strike()).
class BassLinePlayer : public Performer, public SlurringBass, public PluckingHands {
 public:
  void handsNow(PluckFrame* f) const override {
    stringsNow(m_.bass(), n_, f);
    for (int s = 0; s < n_; ++s) f->down[s] = held_[s] || ring_[s] > 0;
  }
  explicit BassLinePlayer(ElectricBassModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool h) override;
  // (PJ_EBASS_KEYFORCE: the key's level, gmKeyDb, is how hard the hand plucks that key, the stroke itself the
  // velocity row's alone, as the double bass's PJ_BASS_KEYFORCE: the finger and pick basses; the slap basses
  // and the fretless take both rows as gains, src/instruments.cc velocityAsGain)
  bool voicesKeys() const override;
  void voiceKey(int midi, double db) override { keyDb_ = db, keyFor_ = midi; }
  // (the player's stream by the voice: its registry entry, Stream::kEbassPlayer; until 2026-12-05 the hand-made
  // (4242 << 32) | s, re-rolled)
  void seed(unsigned s) override { rng_.reseed(streamSeed(Stream::kEbassPlayer, s)); vibRng_.reseed(streamSeed(Stream::kEbassWheelVib, s)); m_.seedVoice(s); }
  // (-play) The left hand's ornaments (src/bassplan.h).
  void setOrnaments(const std::vector<BassOrn>& o) { orns_ = o; ornAt_ = 0; }
  // (-play) The director's tuning (src/basstune.h): the strings rebuilt, the hand counting from the new open strings.
  void setBassTuning(const BassTuning& t);

 protected:
  static constexpr int kStrings = 5;  // (at most: the five-string; n_ of them on this bass)
  int n_ = 4, low_ = 0;               // the strings, the E string's index
  int open_[kStrings] = {28, 33, 38, 43, 0};
  int pos(int s) const { return s - low_; }  // string s as the four-string's (E 0 .. G 3; the low B -1)
  void tuneHand(const BassTuning& t);
  virtual void retuned() {}  // (after setBassTuning: what the player keeps on the new strings)
  // keyDb: the key's row (voiceKey), the hand's pull on that key (keyPull); the stroke's manner (where, how sharp, how
  // fast) stays the velocity's.
  struct Asked { int midi, velocity; BassStroke plan; double keyDb; bool off = false; };  // (off: its key let go already)
  static double keyPull(double keyDb, int velocity, const double slope[3]);
  double keyDb_ = 0;   // (voiceKey: the next key's level, dB, for the key keyFor_)
  int keyFor_ = -1;
  double ur();
  // Before the notes of one moment are struck (how many), and each one: string s at `fret`.
  virtual void begin(int /*count*/) {}
  virtual void strike(int s, int fret, const Asked& a) = 0;
  // What the player adds to the cost of taking note a on string s at fret (the slap player's
  // pops want the D and G strings).
  virtual double cost(int /*s*/, int /*fret*/, const Asked& /*a*/) { return 0; }
  virtual int touchKind(int /*s*/) const { return BassTouch::kPluck; }  // (-out_mp4's fingerboard: how a string is struck)
  // The plan's joins (src/bassplan.h): the left hand alone, a hammer-on or pull-off from the fret the string is stopped at. ring_: a
  // string sounding on past its key into the next note (s yet); glide_: a finger pressed on, over the frets (a scoop's: after its stroke).
  void slur(int s, int from, int fret, double v);
  virtual bool ownSlurs() const { return false; }  // (strike() makes them)
  bool joins_[kStrings] = {};
  double ring_[kStrings] = {};
  struct Glide { bool on = false, hammer = false; double from = 0, to = 0, secs = 0.1, t = 0, last = -1e9, v = 0; } glide_[kStrings];
  ElectricBassModel& m_;
  double sinceNote_ = 10;  // s since the last notes were struck
  double clock_ = 0, bentAt_ = -1e9;  // s played; when the file last bent a note
  long unplayed_ = 0;                 // (double stops' notes no string was left for)
  bool ringOn_ = false;    // the notes let ring into each other (drones, chords): no one-voice rule
  double offDamp_ = 40;    // a released note's damping (1/s)
  int noteOn_[kStrings] = {-1, -1, -1, -1, -1};
  bool held_[kStrings] = {};
  double hand_ = 3;
  int last_ = -1, lastFret_ = 0;  // the string plucked last, its fret

  // (a fretting finger's move due: s to go, the string, the fret)
  struct Move { double in = -1; int s = -1, fret = 0; };

 private:
  void play();
  std::vector<BassOrn> orns_;
  std::size_t ornAt_ = 0;
  const BassOrn* ornNow(int key);
  std::vector<Move> moves_;
  Rng rng_{streamSeed(Stream::kEbassPlayer)};  // (voice 0's until seed())
  std::vector<Asked> asked_;
  // The mod wheel's vibrato on a fretted note (PJ_EBASS_WHEELVIB): the fretting finger pushing the string across the
  // board and letting it back, so the pitch goes up from the note and back (a fret holds the length: a string can only
  // be bent sharp). Its own stream, drawn only on notes the wheel shakes (a file without CC 1 plays as before).
  void wheelNote();
  double wheelVibCents(double dt);
  VibWheel wheel_;
  Rng vibRng_{streamSeed(Stream::kEbassWheelVib)};
  double wheelOn_ = 1, wheelPeak_ = 30, wheelDepth_ = 0, wheelEnv_ = 0, wheelRate_ = 4.7, wheelFrom_ = 0.3;
};

// GM 34: fingerstyle (research/bass_section.md 6.1).
class ElectricBassPlayer : public BassLinePlayer {
 public:
  explicit ElectricBassPlayer(ElectricBassModel& m) : BassLinePlayer(m) {}

 private:
  void strike(int s, int fret, const Asked& a) override;
  int finger_ = 0;  // the finger that plucked last (0 index, 1 middle)
};

// GM 35: a pick (research/pick_bass.md 9.2c). Guitar::pickContact: the hand carries the pick's
// tip aside, the string slips off it. Velocity: how far (0.6-3.2 mm) and how quickly (a push of
// 12 ms at pp, 3 at ff: the string leaves its edge faster, too). Down strokes, and up strokes
// between them while notes come within 0.3 s (along and a little out of the body: a little
// weaker); PJ_PICK_DOWN=1 downstrokes only. Over the pickup's end, 10 cm from the saddle (the
// brightness knob and PJ_PICK_PLACE move it), +-6 mm. The pick (PJ_PICK_MM, 1.0): its stiffness
// and slip. The palm (PJ_PICK_MUTE 0..1) on the string near the saddle, lifted a little on
// accents; Carol Kaye's felt (PJ_PICK_FELT=1) under all four, always; PJ_PICK_CHORDS=1 lets
// strings ring together (drones).
class PickBassPlayer : public BassLinePlayer {
 public:
  explicit PickBassPlayer(ElectricBassModel& m);

 private:
  void begin(int count) override;
  void strike(int s, int fret, const Asked& a) override;
  void retuned() override;
  int touchKind(int) const override { return BassTouch::kPick; }
  bool up_ = false, downOnly_ = false;
  double sixteenthAt_ = -1e9;  // (the beat of the line's last note on an odd sixteenth)
  double place_ = 0.10, kp_ = 6000, slip_ = 0.00015, mute_ = 0, felt_ = 0, upGain_ = 1.3, pushPp_ = 0.012, pushFf_ = 0.003, velExp_ = 1.8;
};

// GM 37 and 38, the slap basses (research/slap_bass_1.md 5.3-5.5, slap_bass_2.md 5.2, 6): the
// same two-pickup bass with its frets as obstacles (Guitar's fretContact), slapped and popped. Each note:
//   - a ghost (low velocity, short): the fretting hand lies on the string unpressed (a deep mute
//     where it lies), and the right hand strikes all the same: a pitchless click off the frets;
//   - a hammer-on or pull-off (a step of 1-3 semitones on the string still held, soon after,
//     not accented): no stroke, the fretting finger comes down (a small knock) or leaves (a small
//     pluck);
//   - a pop (the D and G strings): GM 37 where a line leaps up 9-16 semitones from its last
//     thumbed note, accented high notes, the top of a double stop; GM 38 nearly everything from
//     D2 up, the hand up the neck to keep it on the D and G strings. The finger hooks the string
//     12-25 ms before it lets go (the hook early by that much when the keys come early: noteLead);
//   - otherwise the thumb (Guitar::thump): bouncing off the string at the end of the neck, driving
//     it onto the last frets; quick repeated thumbs alternate down and up (double thumbing); slow
//     heavy ones are rest strokes that come to lie on the next string.
// Played from a file, every key is acted on noteLead later (90 ms): the player sees a short
// note's release, and the next note, before it strikes. Live, nothing is early: the pops' hooks
// make them late, as on a bass.
class SlapBassPlayer : public BassLinePlayer {
 public:
  bool voicesKeys() const override { return false; }  // (its key rows are gains, as its velocity's: velocityAsGain)
  void seed(unsigned s) override { BassLinePlayer::seed(s); leftRng_.reseed(streamSeed(Stream::kSlapLeft, s)); }
  SlapBassPlayer(ElectricBassModel& m, int program);
  ~SlapBassPlayer() override;
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;

 private:
  enum Tech { kThumb, kPop, kGhost, kHammer, kPull, kLeft };  // (kLeft: the fretting hand's slap)
  int touchKind(int s) const override { return pos(s) >= 2 ? BassTouch::kPop : BassTouch::kSlap; }
  struct Pend {
    int midi, vel;
    double t;          // when the key came (the player's clock)
    bool on;
    bool decided = false, prevHeld = false;
    int tech = kThumb;
    double pre = 0;    // how long before its time it starts (the pop's hook)
    BassStroke plan = {};   // (src/bassplan.h)
  };
  void begin(int count) override;
  bool ownSlurs() const override { return true; }
  double cost(int s, int fret, const Asked& a) override;
  void strike(int s, int fret, const Asked& a) override;
  void decide(size_t i);
  Rng leftRng_{streamSeed(Stream::kSlapLeft)};  // (the fretting hand's slap: when, how hard, where; seed())
  int prog_;
  double wait_ = 0, now_ = 0;
  std::vector<Pend> pend_;
  int tech_[128];          // the technique decided for each key about to be struck
  double rise_[128];       // a pop's hook (s)
  double delay_[128];      // how much later than it could (struck with the keys that came with it)
  bool keyDown_[128] = {};
  double offAt_[128];
  // The line so far: the last note (key, when, velocity), the last thumbed one, the velocity's
  // running mean, the lowest key of late; the last thumb's time and stroke (up: double thumbing).
  int lastArr_ = -1;        // the last key to come (for legato)
  int lastMidi_ = -1, lastVel_ = 64, thumbMidi_ = -1, lowMidi_ = 127, chord_ = 1, chordIdx_ = 0;
  double lastT_ = -10, thumbT_ = -10, meanVel_ = 80, lowT_ = -10, lastThumbAt_ = -10, popT_ = -10;
  bool up_ = false;
  int count_[7] = {};      // thumbs, pops, ghosts, hammers, pull-offs, upstrokes, left-hand slaps (PJ_SLAP_COUNT)
  // Knobs.
  double popBias_ = 1, thumbV_ = 1, thumbAt_ = 0.265, ghostV_ = 40;
  bool log_ = false, lhSlap_ = true;
  int force_ = 0;
  double flesh_ = 0;  // the thumb's flesh: its damping (s/m)
  double thumbAngle_ = 1.3, thumbLight_ = 1;
};

}  // namespace pajupilli
