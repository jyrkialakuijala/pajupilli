// A band's own noise on its stage (the owner, 2026-12-01: "more roughness in bluegrass, like the band syncing with 'hey' 'yi-haa' or
// stomping or similar, it is too 'studio'"). Four people, each in a place of the room: a boot on a wooden floor, a voice
// (src/singer.h's tract shouting; words by src/bandwords.h) and beside each a listener's pair of hands (src/clap.h). Planned from the
// music (planBandLife), never over the tune's beginning:
//   - foot, hands and fingers are variations of one thing, one after another, each for 32 bars if there is room and at least 16, with
//     pauses of eight bars between some (none of them, or a single foot softly); they begin a few bars into a solo and run over where the
//     lead changes hands:
//       one foot, or two or four joining one by one: boots on the bass's beats, 2-5 ms loose, softer in the plain fours;
//       the hands on 2 and 4, two or four people joining one by one; always the last stretch, to four bars before the end (two if slow);
//       the hands of one whose part rests (four bars on end are enough), on 2 and 4 on the body of the instrument they hold, from two
//       bars after their last note to a bar before their next; in a stretch of their own a groove (the owner): 1 the fist, 2 the
//       fingers (or knuckles), 3 the palm, 4-and the fingers rolled; in the small bodies the fist and palm become the palm and fingers;
//       at times for four bars another beat (palm-palm-palm-palm, fist-palm-palm-palm,
//       fist-fingers-fist-fingers, fist-palm-fingers-roll); just 2 and 4 in its first two bars, and softly in a pause or under a single foot
//       when they rest a short while (4 to 12 bars). The body: its air and wood
//       modes, struck by three fingertips, two knuckles, the palm (wide: the low modes, and it lies a moment on the wood) or
//       the side of a fist (heavy and soft: the air and the lowest wood), or fingers rolled one after another (the place a little
//       different each time), the
//       strings damped.
//   - the voices only where a solo is ending (the owner: "they shouldn't shout something when someone just started their solo ... first
//     beat of last bar or any beat on second last bar"): the next one's name ("Fiddle!"), "last time!" before the last solo, once "take it home!", or a "hey!"
//     together; over before the next begins. A cue (a name, "last time", "take it home" ...) has space around it: no cheer ("hey", "yeah",
//     "go on", "pick it", a yee-haw) within PJ_BAND_SPACE s of it (the owner: "those need some space around them");
//   - in a long solo, at the end of an eight of its later part by the same rule, "pick it!", "go on!"; "one more time!" where its next
//     part repeats the one before; "take it home!" when it ends soon (before its last four bars, within 10 s); a whoop and a yee-haw after the last note;
//   Who leads: bar by bar, the loudest part of single notes (its velocity x its volume), three bars of four.
// Not notes: nothing in the file moves. PJ_BAND_LIFE 1 (0: none; 2: alone, the instruments silent), PJ_BAND_STOMP, PJ_BAND_SHOUT,
// PJ_BAND_WORDS, PJ_BAND_CLAP and PJ_BAND_TAP dB, PJ_BAND_CALLS x how often (every voice: 0 none), PJ_BAND_REST x how many pauses, PJ_BAND_SPACE (6) s between them, PJ_BAND_DEBUG 1: the plan.
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "bandwords.h"
#include "clap.h"
#include "freeplan.h"
#include "rng.h"
#include "singer.h"

namespace pajupilli {

struct LifeEvent {
  enum Kind { kStomp, kHey, kHup, kYeeHaw, kWhoop, kWord, kClap, kTap };
  double t = 0;      // s, the song's clock
  int who = 0;       // 0 .. 3
  Kind kind = kStomp;
  double strength = 1;
  std::shared_ptr<const SpokenCall> said = nullptr;  // kWord
  bool cue = false;  // a word that tells something: no cheer near it
  int box = 0;       // kTap: whose body (0 guitar, 1 double bass, 2 banjo, 3 fiddle)
  enum Stroke { kFingers, kKnuckles, kPalm, kFist, kRoll };
  Stroke stroke = kFingers;  // kTap: with what (kRoll: one finger of a roll)
};
struct LifeNote { double t, beat; int ch, key, program; float loud; };  // by onset; ch 0 .. 15; loud: velocity x volume
struct LifePlan {
  std::vector<LifeEvent> ev;  // by time
  std::string summary;
};
// bars: where each bar begins (quarters), and the last one's end. from: the beat the tune begins at.
LifePlan planBandLife(const std::vector<LifeNote>& notes, const std::vector<double>& beatTimes, const std::vector<double>& bars, double from,
                      const FreePlan& free);

// One person: sample() gives what they make, at 48 kHz, from the song's clock at t0.
class BandPerson {
 public:
  BandPerson(int who, const std::vector<LifeEvent>& ev, double fs, double t0);
  void render(float* out, int n);

 private:
  void startStomp(double strength);
  void startShout(LifeEvent::Kind k, double strength);
  float stomp();
  float shout();
  int who_;
  std::vector<LifeEvent> ev_;
  std::size_t next_ = 0;
  double fs_, t_;
  Rng rng_;
  // The boot: heel then ball, the floor's modes, the sole's click.
  static constexpr int kModes = 7;
  struct Contact { double t = 1e9, at = 0, len = 0.006, force = 0, click = 0; } sole_[6];
  int soleNext_ = 0;
  float re_[kModes] = {}, im_[kModes] = {}, c_[kModes] = {}, s_[kModes] = {};
  float click_ = 0, hp_ = 0, lp_ = 0;
  // The words, and the hands beside.
  std::shared_ptr<const SpokenCall> say_;
  std::size_t sayAt_ = 0;
  float sayGain_ = 1;
  std::unique_ptr<ClapModel> hands_;
  // The fingers on the instrument's body.
  static constexpr int kBoxModes = 9;
  struct Finger { double t = 1e9, at = 0, len = 0.002, force = 0; float skin = 1, bone = 0; float place[kBoxModes] = {}; } fing_[8];
  int fingNext_ = 0, box_ = -1;
  float bre_[kBoxModes] = {}, bim_[kBoxModes] = {}, bc_[kBoxModes] = {}, bs_[kBoxModes] = {}, bshare_[kBoxModes] = {};
  float skin_ = 0, skinLp_ = 0, skinHp_ = 0, bone_ = 0, boneLp_ = 0, boneHp_ = 0;
  int muteLeft_ = 0;  // (a palm or a fist left on the wood a moment: the modes damped)
  float mute_ = 1;
  void setBox(int box);
  void startTap(double strength, LifeEvent::Stroke how);
  float tap();
  Rng tapRng_;
  // The voice.
  Singer v_;
  LifeEvent::Kind kind_ = LifeEvent::kHey;
  double vt_ = 1e9, len_ = 0, f_ = 200, lung_ = 2000, note_ = 45, gain_ = 1, wob_ = 0;
  int ctl_ = 0;
};

}  // namespace pajupilli
