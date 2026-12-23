// A large harpsichord (research/harpsichord.md, research/harpsichord_clavi.md):
// a North German double of the Hass kind, 61 keys F1 .. F6, four choirs of
// strings: two at pitch (8'), one an octave up (4'), one an octave down
// (16'). On the grand's engine (piano.h): each string is one "key" of it, a
// plectrum in the hammer's place, a cloth damper in every jack.
//
//   - A register is a row of jacks plucking one choir. The registers are
//     switches: on, its jacks pluck; off, its strings keep their dampers on
//     and only ring along a little through the bridge.
//   - The pluck: the jack rises at the key's speed, its plectrum bends under
//     the string and lets go at a fixed force (the voicing). How hard the key
//     is struck changes the sound hardly at all, as on the instrument; the
//     rows do not pluck together but one after another (the stagger).
//   - The rows pluck at different places: the back 8' an eighth of the
//     string from the nut in the bass to a third in the treble, the front 8'
//     15 mm nearer the nut for a nasal upper-manual echo voice (PJ_HPSI_NASAL_UPPER=1;
//     0: 15 mm further on, rounder), the 16' nearer the nut.
//   - The two directions a string swings in are tuned 0.8 % apart by the
//     bridge pin: the tone's slow beating and its two-stage decay.
//   - The buff (lute) stop rests felt lightly against the strings near the nut
//     (PJ_HPSI_BUFF, or automatically on quiet echoes when PJ_HPSI_BUFF_LEVEL > 0).
//
//   - Its own soundboards (tools/harpsichordboard.py, src/harpsichordboard_data.h):
//     a thin spruce main board (2.6-5 mm, grain along the spine, unbarred under
//     the bridges) with the 8' bridge, the 4' bridge, the 4' hitch-pin rail
//     and a cut-off bar, ribs and the rose before it; the 16' on its own strip
//     of board by the bentside behind the 8' hitch-pin rail, as Hass built it.
//     Each string on its own bridge where its length puts it; a crossed pair
//     over the board towards the bentside (PJ_HPSI_MIC*). PJ_HPSI_GRANDBOARD=1:
//     the first form's grand board and microphones, for comparison.
//
// (Not built yet: the lengths behind the bridges, the air in the case, and
// the pedal instrument of the plan.)
#pragma once

#include <string>

#include <vector>

#include "performer.h"
#include "piano.h"
#include "pianoinst.h"
#include "rng.h"

namespace pajupilli {

bool harpsichord(const Instrument& inst);  // -inst harpsichord, harpsichord-8, harpsichord-full
// The registration plan's style (HarpsichordPlayer, PJ_HPSI_PLAN): 0 German / orchestral (the default: this instrument's
// own), 1 French, 2 Italian / intimate; by the composer (and the title), harpsichordStyleOf; set once a piece.
int harpsichordStyleOf(const std::string& composer, const std::string& title);
void setHarpsichordStyle(int style);
PianoDesign harpsichordDesign(const char* name);

// The player. The registers: `harpsichord` follows the terraced registration plan (PJ_HPSI_PLAN=1) by default
// (unless PJ_HPSI_STOPS or non-auto PJ_HPSI_COUPLE is given; uncued it plays 8' + 8'), `-8` plays the back 8' alone,
// and `-full` plays 16' 8' 8' 4' (excluding the terraced plan); PJ_HPSI_STOPS (e.g. "16,8,4") overrides all presets.
// The sustain pedal: none by default, as a period harpsichord has none (a file's CC 64 is a
// pianist's pedalling, and it drew the 16' and the 4' in the middle of a piece: OrchestraReview, keyboards
// 12); PJ_HPSI_PEDAL=1: a register pedal, as the revival instruments had: down, it adds the 16' and the 4'
// to what is drawn (including when PJ_HPSI_PLAN=1; they take hold at the next pluck). Keys outside F1 .. F6 are folded in by octaves.
class HarpsichordPlayer : public Performer {
 public:
  static constexpr int kChoirs = 4, kKeys = 61, kLow = 29;  // choirs: 8' back, 8' front, 4', 16'
  explicit HarpsichordPlayer(PianoModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool h) override { hold_ = h; }
  void seed(unsigned s) override { rng_.reseed(streamSeed(Stream::kHpsiQuill, s)); }
  // The manual the last key was played on: 0 the lower (the 8's coupled, the forte), 1 the upper (the front 8' alone,
  // the echoes); for -out_mp4's two manuals.
  int lastManual() const { return lastManual_; }
  // The next key's hand (src/midifile.cc harpsichordHands): 1 the melody's, 0 the accompaniment's, -1 one line.
  void setHand(int h) { hand_ = h; }

 private:
  bool buff_[kChoirs] = {};  // (a row with the buff (lute) stop on: its felt resting on the strings by the nut)
  int lastManual_ = 0, hand_ = -1;
  // (the registration plan, PJ_HPSI_PLAN: on; its last terrace level, its 16' at it; the bass's onsets a second, a
  // leaky count over 2 s; the clock)
  bool plan_ = false, plan16_ = false;
  int rows_[kKeys] = {};  // (the rows each key plucked last: its jacks' return ticks)
  float planL_ = -1;
  double bassRate_ = 0, bassT_ = 0, clock_ = 0;
  int keyOf(int midi) const;
  PianoModel& m_;
  Rng rng_{streamSeed(Stream::kHpsiQuill, 0)};
  bool on_[kChoirs] = {true, true, false, false};
  bool down_[kKeys] = {};
  struct Due { double in; int key; double speed; bool buff = false; };
  std::vector<Due> due_;  // jacks on their way up (coalesced per string, capped at kChoirs * kKeys)
  // Wooden jack-return tick & rail thump on key release (PJ_HPSI_JACKTICK): fixed-size ring buffer.
  static constexpr int kMaxTicks = 32;
  struct JackTick { double in = 0, t = 0, fRail = 0, fTongue = 0, amp = 0; bool on = false; };
  JackTick ticks_[kMaxTicks] = {};
  int tickNext_ = 0;
};

}  // namespace pajupilli
