// The GM ethnic and percussive families on the modal engine (modal.h), as
// instruments of the program (-inst sitar, banjo, shamisen, koto, kalimba,
// fiddle, tinkle-bell, agogo, steel-drums, woodblock, taiko, reverse-cymbal).
// One voice is one instrument: its player gives the keys to its strings,
// tines, note areas or bells (the ensemble's pool is one voice).
#pragma once

#include <vector>

#include <memory>

#include "jhala.h"
#include "pluckhands.h"
#include "modal.h"
#include "sfx.h"
#include "banjoplan.h"
#include "bellmoves.h"
#include "heldhands.h"
#include "kotoplan.h"
#include "performer.h"
#include "rattle.h"
#include "struckhands.h"
#include "roll.h"
#include "tube.h"

namespace pajupilli {

// How the piece tunes the sitar: its strings `shift` semitones off the C# set; the raga's Sa `sa` semitones over
// theirs (0: on it).
struct SitarTuning { int shift = 0, sa = 0; };
SitarTuning sitarTuning();

class ModalModel : public Tube {
 public:
  void seed(unsigned s) override {
    Tube::seed(s);
    if (sfx) sfx->seed(s);
    if (rattle_) rattle_->setup(fs_, streamSeed(Stream::kMbiraRattle, s), rattle_->n);
  }

 public:
  enum Type { kSitar, kBanjo, kShamisen, kKoto, kKalimba, kFiddle, kTinkle, kAgogo, kSteelpan, kWoodblock, kTaiko,
              kRevCymbal,
              // GM 12 (the chromatic percussion).
              kVibraphone,
              // The sound effects (GM 121-128: sfx.h).
              kFretNoise, kBreathNoise, kSeashore, kBirdTweet, kTelephone, kHelicopter, kApplause, kGunshot };
  explicit ModalModel(const Instrument& inst);
  Type type() const { return type_; }
  ModalSet& set() { return set_; }
  bool asleep() const;
  double testResponse() const override { return last_; }
  const float* takeSide(int n) override;
  void resetAir() override;
  // The vibraphone's bars at their places on the frame (vibPlace()), and the rest of the sound (the
  // DC blocker's share, the key ticks) at its centre: the last part.
  int parts() const override { return partPlace_.empty() ? Tube::parts() : int(partPlace_.size()) / 3; }
  const float* partPlaces() const override { return partPlace_.empty() ? Tube::partPlaces() : partPlace_.data(); }
  const float* takePart(int n, int j) override;
  const float* partLobes() const override { return partLobe_.empty() ? Tube::partLobes() : partLobe_.data(); }
  // The tinkle bell's church bells and handbells, each at its own place (src/bellmoves.h), the rest at the middle: the last part.
  void placeBells(const BellSeats& seats);
  void bellTuned(int vib, int midi) { if (seats_.n > 0) seatOfVib_[vib] = seats_.of[midi & 127]; }
  // Bar i's place (m from the frame's centre: x to the player's right, y away from the player,
  // towards the audience; z 0: one plane, the damper pressing both rows).
  static void vibPlace(int i, double* x, double* y);

  // The instrument's own data (set by its builder, used by its player).
  struct Str {
    double f0 = 110, fNom = 0, L = 0.65, T = 60, mu = 1e-3;  // physical open freq, nominal open freq (if pre-compensated), length (m), tension (N), mass/length (kg/m)
    double pluckAt = 0.15;                                   // share of the length from the bridge
    int vib = 0;                                             // its vibrator
    int openMidi = -1;                                       // open MIDI key (for koto/banjo; avoids f0/440 reverse-computation)
    // How it was made (to make it again, stopped shorter): inharmonicity,
    // modes, losses, the two directions' split, y only; its obstacles (from
    // the bridge: x, width, height, stiffness).
    double B = 0, t0 = 1, fc = 1, split = 0;
    int n = 0;
    bool one = false;
    struct Contact { double x, w, h, K; };
    std::vector<Contact> contacts;
    double fStop = 0;  // the stopped note it sounds now (0: open)
    // Its tension's modulation (ModalSet::Def::ea): the wire's EA (N; 0: none), the length that stretches
    // beyond the sounding part (m: behind the bridge to the tailpiece), the break angle's sine there.
    double EA = 0, after = 0, sinB = 0;
  };
  // String si stopped to sound f (a finger on a fret or the neck): a shorter
  // string at the same tension, its modes, mass, bridge force and obstacles
  // made again. (An obstacle at the nut's end moves with the finger: only the
  // open string reaches it.)
  void stopString(int si, double f);
  // ... while it rings (the left hand): its motion carried over to the new length.
  void moveString(int si, double f);
  std::vector<Str> strings;  // the strings (or tines, note areas, bells) in order
  int pool = 0;              // struck things: how many vibrators take turns
  // The reverse cymbal: a crash rendered once (the physical cymbal, src/modal.cc
  // with its cascade), played backwards.
  // (PJ_REVCYM_CRASH 1: the kit's own 16 in crash, src/cymbal.h, struck on the edge with the
  // shoulder at three speeds, each kept with its side; a stroke's velocity blends two of them. 0:
  // the one modal bank as before. Each swell lets go over PJ_REVCYM_REL s (to -60 dB) at its
  // note-off, and a new note-on lets the one before go so, not cut: two at a time.)
  std::vector<float> rev[3], revSide[3];
  int revLayers = 1;
  struct RevVoice {
    double pos = -1, rate = 1, gain = 0, env = 1;
    double wait = 0;  // (samples before it begins: a planned swell longer than the reversed crash)
    bool planned = false;  // (timed to its target: the key let go earlier does not cut it; it ends at its peak)
    float w[3] = {1, 0, 0};
    bool rel = false;
    double in = 0;  // (its way in, 0 .. 1: it starts within the crash's ring, not at a zero)
  };
  RevVoice revV[2];
  double revRel = 0;  // the release's step (x per sample; 0: cut at once, as before)
  bool revSinc = false;
  static constexpr int kRevW = 8, kRevRes = 256;  // the read's kernel: zero crossings a side, points per one
  std::vector<float> revKern;
  double gain = 1;
  std::unique_ptr<Sfx> sfx;  // the sound effects
  // The fiddle's strings: bowed waveguides (Smith; STK's Bowed): the string
  // split at the bow into two delay lines (bow to nut and back, bow to
  // bridge and back), the bow's friction where they meet (a stick-slip
  // table), the bridge's lossy reflection, whose force drives the body.
  struct Bowed {
    static constexpr int kN = 2048;
    float neck[kN] = {}, bridge[kN] = {};
    int pos = 0;
    double f = 440, beta = 0.08, fNow = 440;
    double vel = 0, velTo = 0, press = 0, pressTo = 0;  // bow speed (STK units) and pressure 0..1
    float lp = 0, damp = 0.995f;                         // the bridge's reflection filter; the reflections' loss
    bool active = false;
    int quiet = 0;                                       // quiet samples since bow lifted (for asleep() recovery)
    float step(float* bridgeForce);
  };
  Bowed bowed[4];
  // The vibraphone: bar i (MIDI 53 + i) is vibrator i; its fundamental is
  // mode 0, the air in its resonator mode kVibAir, coupled by a spring the
  // fan's discs open and close.
  static constexpr int kVibLo = 53, kVibBars = 37, kVibAir = 6, kVibHigh = 8;

 private:
  void controlStep() override {}
  float sample() override;
  void testClick(double impulse) override { set_.push(float(impulse * fs())); }  // (Tube::testClick: the bridge)
  void build();
  void build1();
  Type type_;
  ModalSet set_;
  float last_ = 0;
  // The mbira's machachara (rattle.h; PJ_MBIRA_BUZZ): the rattles, the board's acceleration (m/s^2) a unit of
  // the model's signal gives, and the rattles' sound into it; plus optional deze gourd resonator
  // (PJ_MBIRA_DEZE) and per-instrument Nyamaropa non-equal tuning offsets (PJ_MBIRA_NYAMAROPA).
  std::unique_ptr<RattleBank> rattle_;
  double rattleIn_ = 0, rattleOut_ = 0;
  bool dezeOn_ = false;
  double dezeB_[2][3] = {{1, 0, 0}, {1, 0, 0}};
  double dezeA_[2][2] = {{0, 0}, {0, 0}};
  double dezeZ_[2][2] = {{0, 0}, {0, 0}};
  double mbiraCents_[12] = {};
  bool hasMbiraTuning_ = false;
  double mbiraPk_ = 0, mbiraTk_ = 0;
 public:
  double mbiraCents(int midi) const { return mbiraCents_[((midi % 12) + 12) % 12]; }
  bool hasMbiraTuning() const { return hasMbiraTuning_; }
  bool hasRattle() const { return rattle_ != nullptr; }
 private:
  std::vector<float> side_, sideOut_;
  std::vector<float> partPlace_, partLobe_;
  BellSeats seats_;
  signed char seatOfVib_[ModalSet::kMaxVib];
  std::vector<std::vector<float>> part_;
  std::vector<float> partOut_;
};

class ModalPlayer : public Performer, public PluckingHands, public StrikingHands, public HeldHands {
 public:
  double bendCents() const override;  // (sitar 500 c upward meend; koto 200 c whole-tone oshide; others 100 c)
  explicit ModalPlayer(ModalModel& m);
  void handsNow(PluckFrame* f) const override;  // (the banjo's, the sitar's, the shamisen's)
  bool struckShape(StruckShape* s) const override;  // (the vibraphone's)
  void struckNow(StruckFrame* f) const override;
  bool heldNow(std::vector<float>* v) const override;  // (the koto's)
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  // (The reverse cymbal with its strokes by velocity: the key's row sets its swell's level as the row
  // was fitted, through the stroke it would have asked for, but not the strokes' blend, which the
  // file's velocity alone chooses: the row's +-10 dB would have changed the swell's colour.)
  bool voicesKeys() const override { return m_.type() == ModalModel::kRevCymbal && m_.revLayers > 1; }
  void voiceKey(int midi, double db) override { revKeyDb_[midi & 127] = db; }
  void rawVelocity(int vel) override { revRawVel_ = vel; }
  void render(float* out, int n) override;
  void setHold(bool h) override;
  // The vibraphone's damper bar by the pedal's depth (half pedalling: the bar resting lightly on
  // the bars no longer held, they ring shorter); the rest as on/off.
  void sustainPedal(int cc) override;
  void seed(unsigned s) override;
  // The vibraphone's motor live: K4 how far the discs turn the tubes off (0: left open), K5 its speed.
  bool setKnob(int k, double x) override;
  // (-play) The motor as the vibist sets it through the piece: from each step's time (s, the
  // song's clock) its tremolo hz, gliding there over ~1 s (the knob, the motor's inertia); a step
  // locked to the beat brings its openings onto that grid (an opening at the step's start) within
  // the glide, else the shaft runs on from where it was. Empty: back to the knobs.
  struct MotorStep { double t, hz; bool locked; };
  void setMotorPlan(const std::vector<MotorStep>& plan);
  // (-play) The reverse cymbal's swells timed to their targets (Phrasing.md 3.1 item 10): for each note begun at on
  // (s, the song's clock), the swell's length to its peak (s), so that it peaks and is cut on the downbeat or the
  // note's end it leads into. A note not in the plan swells as before (2.2 s, faster for higher keys).
  struct RevSwell { double on, swell; };
  void setRevPlan(const std::vector<RevSwell>& plan) { revPlan_ = plan; revPlanAt_ = 0; }
  // (-play) The koto's ji through the piece (src/kotoplan.h): each string moved to its planned
  // pitch when next plucked. Empty: the hirajoshi on D (live).
  void setKotoPlan(const KotoPlan& plan);
  // (-play) The banjo's left hand through the piece (src/banjoplan.h).
  void setBanjoPlan(const std::vector<BanjoSlur>& plan) { banjo_ = plan; banjoAt_ = 0; }
  // The koto tunes each pluck by ear (research/koto_expressive.md 2): the band it hears, its own
  // ringing strings too ("jyrki-spectral", as the organ's pipes and the winds), and reports it.
  void setBand(const SoundingSet* band, int self) override { band_ = band; self_ = self; }
  double tuning(int key) const override { return kotoCents_[key & 127]; }

 private:
  double revKeyDb_[128] = {};         // (the reverse cymbal: each key's level, dB)
  int revRawVel_ = -1;                // (unremapped file velocity for next reverse-cymbal noteOn)
  std::size_t revPlanAt_ = 0;
  double glideUntil_[ModalSet::kMaxVib] = {};  // active timed-glide deadline (clock_ s) so bend/vibrato does not abort it
  double wheelHoldCents() const;      // held pitch-wheel cents for sitar/koto/banjo/shamisen
  int pickString(int midi) const;    // fretted/stopped strings: the string for a key
  int nextInPool();                  // struck things: the next vibrator
  ModalModel& m_;
  ModalSet& s_;
  // The banjo's left hand: the plan; a string to ring on past its key (until: clock_), the key it sounded; a slide under way.
  std::vector<BanjoSlur> banjo_;
  std::size_t banjoAt_ = 0;
  double ringTo_[5] = {};
  // (a banjo's or a shamisen's string let go: when the lifting finger has stopped it, the string is open again
  // and free, by vibrator; 0: none due. PJ_MODAL_LIFT, the seconds, 0: damped and stopped until plucked again)
  double liftAt_[ModalSet::kMaxVib] = {};
  void liftLater(int vib);
  int rang_[5] = {-1, -1, -1, -1, -1};
  struct Slide { int key = -1, to = -1; double next = 0, every = 0, amp = 0; } slide_[5];
  const BanjoSlur* banjoNow(int key);
  void banjoTouch(int si, BanjoSlur::How how, double amp, double oldLen);
  // The sitar's and the shamisen's hands (2026-12-05): the last stroke of the right hand (when, its velocity,
  // its string, up or ra), each key's velocity; the left hand's own pluck or hammer on string si, already at
  // its new length (oldLen: where the finger left).
  double strokeAt_ = -1e9;
  int strokeVel_ = 0, strokeSi_ = -1;
  bool strokeUp_ = false;
  // The sitar's chikari in the melody's gaps: the next sweep (-1: none), how many are left, their spacing and
  // force.
  double chikariNext_ = -1, chikariStep_ = 0, chikariAmp_ = 0;
  int chikariLeft_ = 0;
  JhalaEar jhala_;
  int velOf_[128] = {};
  int lastKey_[ModalSet::kMaxVib] = {};  // (the key each vibrator sounded last, its key let go or not)
  void fingerTouch(int si, bool pull, double amp, double oldLen);
  int keyOf_[ModalSet::kMaxVib];     // the key each vibrator sounds (-1: none)
  int vibOf_[128];                   // the vibrator a key sounds (-1: none)
  int tunedTo_[ModalSet::kMaxVib];   // (the kalimba) the key a tine is tuned to now, sounding or not (-1: none)
  double sinceOn_[ModalSet::kMaxVib] = {};
  double lastCents_[ModalSet::kMaxVib] = {};  // the bend last applied to each
  int next_ = 0;
  double tookAt_[ModalSet::kMaxVib] = {};  // (when nextInPool() gave it, 1 s on: 0 never)
  bool hold_ = false;
  bool held_[128] = {};
  bool pendingOff_[128] = {};  // deferred noteOff while hold_ is active (covers sfx and reverse-cymbal too)
  double bend_ = 0, clock_ = 0;
  VibWheel vib_;  // the fiddle's vibrato (vibwheel.h)
  double fanPh_ = 0;  // the vibraphone's fan shaft (rad)
  double fanDepth_ = 1, fanRate_ = 0.7;  // (its motor: running by default, the slowest tremolo)
  // (-play: the motor's plan; each step's disc angle at its start, and the correction the glide
  // takes away (to the grid, a locked step))
  // (the vibraphone's damper bar: the pedal's depth 0 up .. 1 down, each bar's key let go)
  double pedalFree_ = 0;
  bool released_[ModalSet::kMaxVib] = {};
  double barDamp() const;
  static constexpr double kMotorGlide = 1.0;
  std::vector<MotorStep> motor_;
  std::vector<double> motorTh_, motorCorr_, motorFrom_;
  size_t motorAt_ = 0;
  double motorAngle(double t);
  // The koto (research/koto_expressive.md): the plan and where in it; each string's open pitch now
  // (its ji); each string's note as a ratio of its open pitch (the pitch wheel bends from it); each
  // key's tuning (c, as the band hears it); when the left hand last went to press a string.
  std::vector<KotoTuning> kotoPlan_;
  std::vector<KotoStroke> kotoStrokes_;  // the part's fingering (empty live)
  size_t kotoStrokeAt_ = 0;
  double kotoLastT_ = -1e9;              // (live: the last pluck, its key and finger)
  int kotoLastKey_ = -1, kotoLastFinger_ = kKotoThumb;
  int kotoFingerFor(int midi, double now);
  void kotoStroke(int si, int vib, int finger, double amp, int key);
  int kotoStruck_ = 0, kotoStruckOn_ = 0, kotoStruckBy_ = 0;  // (-out_mp4: how many strokes, the last one's string and finger)
  size_t kotoAt_ = 0;
  int kotoOpen_[13] = {};
  double kotoJi_[13] = {};      // each open string's tuning (c): the tuner's, then nudged by the band
  int kotoTunedFor_[13] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};  // ... the open pitch it was tuned for
  double kotoRatio_[ModalSet::kMaxVib] = {};
  double kotoCents_[128] = {};
  double pressAt_ = -1e9;
  const SoundingSet* band_ = nullptr;
  int self_ = -1;
  double kotoPull(int si, int key, int fileKey, double* weight, bool hearOwn = true) const;
  // A struck note's tuning by ear (the bars' and the bells' rule): d's own partials pulled to the band's (cents, within
  // 15; 0: no band, a maqam, or PJ_BARS_TUNE 0).
  double strikeCents(const ModalSet::Def& d, int fileKey) const;
  bool foldsKeys() const;  // (a key outside the compass played octaves in)
  void kotoTune(const int open[13]);
  void kotoNote(int midi, double amp, int& vib);
  int bowKey_ = -1;   // the fiddle: the key under the bow
  double bowDir_ = 1, bowClock_ = 0, bowTarget_ = 0;
  Rng rng_{4711};
  double taikoMean_ = -1, taikoWander_ = 0;  // (the strokes' running mean velocity; where the bachi has wandered, -1 .. 1)
  double urand() { return rng_.sym(); }  // -1 .. 1
  // The steel pan's roll on a long note (src/roll.h): its first stroke's velocity (0 .. 1).
  std::vector<RevSwell> revPlan_;
  MalletRoll panRoll_;
  double rollV_ = 0;
  void rollStrokes();
};

}  // namespace pajupilli
