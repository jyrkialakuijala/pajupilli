// The drum kit: General MIDI's drum keys (channel 10: 35 .. 87, GS's and XG's
// below 35) on the percussion that is built. The MIDI file player (-play) asks
// drumFor() which instrument plays a key; live (-inst drums, -pads drums) plays a
// DrumKit: one small pool for each of those instruments, all in the same room.
// Every key 35 .. 87 has its own model (the kick, the snares, hi-hat, cymbals,
// toms, the hand drums and small percussion).
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "calibrate.h"
#include "ensemble.h"
#include "instrument.h"

namespace pajupilli {

// A drum key to an instrument built and the key it plays there (before that
// instrument's transposition); {nullptr, -1}: not built, silent.
struct Drum { const char* inst; int key; };
// Which drummer plays. kBrush: the file's drum channel selects a Brush kit
// (its program, as sent: 40 .. 47; XG uses the same numbers), or
// PJ_KIT=brush asks for it: brushes, and key 40 is the held swirl. kJazz: its
// program 32 .. 39, PJ_KIT=jazz, or (-play) a jazz group, a piano and an upright
// bass in the file: the brushed snare. kStandard: the usual file: the stick snare.
enum class Kit { kStandard, kJazz, kBrush };
inline Kit kitFor(int program) {
  return program >= 40 && program <= 47 ? Kit::kBrush : program >= 32 && program <= 39 ? Kit::kJazz : Kit::kStandard;
}
// The drum machine's kit a program chooses, as GS numbers them from 0: 24 (Electronic), 25 (TR-808), 26 (Dance, and since
// 2026-12-20 GS's TR-909, 30: src/drummachine.h); 0: none, the acoustic kits' (GS's other machines, its CR-78, TR-606 and
// TR-707, 27 .. 29, and its Techno, 11, are not built: the Standard kit plays them).
inline int machineKit(int program) { return program >= 24 && program <= 26 ? program : program == 30 ? 26 : 0; }
bool brushKitWanted();
// The live kit by PJ_KIT (drumkit.cc): the drummer and the kit program.
void liveKit(Kit* kit, int* program);
// gs: the file says it is GS or General MIDI 2 (what the keys below 35
// mean; else they are read as XG's).
// program: the drum channel's kit program as sent (-1: not said): the Orchestra kit (48) has its timpani
// and concert drums (drumkit.cc).
Drum drumFor(int gmKey, Kit kit = brushKitWanted() ? Kit::kBrush : Kit::kStandard, bool gs = false, int program = -1);
bool orchestraKit(int program);
// GS's SFX kit (program 57, 56 as sent): the key a file's SFX key is played on (the free keys under 13),
// or -1 where its effect is not built; drumFor(that key, ..., 56) names the effect.
int sfxKitKey(int gsKey);
// The kit the piece is played with (-play: its drum channel's at the first stroke; live: the DrumKit's): its
// drums' gains (drumGainDb, drumTrimDb) are that kit's.
// (This, the chosen kick and its tuning, its length's plan and which shaker plays for the triangle are the process's: one piece, or one
// live kit, at a time. Written while the piece is planned, before a voice sounds; never reset: a second piece is a second run.)
Kit getDrumKitNow();
void setDrumKitNow(Kit k);
std::uint64_t drumTrimEpoch();
void bumpDrumTrimEpoch();
// The charrasca's keys (down, up, down winding down, long) in a piece where it plays for the triangle (src/midifile.cc).
constexpr int kKeyCharrasca = 120;  // (88 .. 119 are the cowbell's strokes, 124 .. 127 the brushes')
bool& charrascaPlays();
// The caxixi's keys (the gourd, the woven side) in a piece where it plays for the triangle (EthnicBeats.md).
constexpr int kKeyCaxixi = 2;
bool& caxixiPlays();
// The stroke that sounds a key at the SoundFonts' level for this velocity, and the instrument's
// gain (dB) that goes with it (drumkit.cc; tools/gmcompare.py kits --emit).
// gs: as drumFor's (a key under 35 played on a snare takes the map of the key that plays the same stroke).
int drumVelocity(int gmKey, Kit kit, int velocity, int program = -1, bool gs = false);
double drumGainDb(const char* inst);  // the player's share (the room hears it)
// The drum table's rows (src/drumcal_data.h; PJ_DRUMCAL_TABLE=0: the table of 2026-11-21, drumcal_old_data.h).
struct DrumCal;
const DrumCal* drumCalRows(int* n);
// The bass drum the drummer brought for this piece (src/kick.cc kKicks): keys 35 and 36 play it.
// Chosen by chooseKick from the piece's setup (-play); nullptr: the 18" jazz kick. PJ_KICK_KIND
// names one for every piece. The kinds share the 18"'s calibration (one key map, one gain).
struct KickSetup {
  bool jazz = false, amped = false, ballad = false, classical = false;
  double bpm = 120;
  int parts = 0;          // melodic channels (not the drums)
  int horns = 0;          // ... of them saxes and brass (GM 57 .. 72)
  int orchestral = 0;     // ... strings, orchestral brass, woodwinds, timpani (GM 41 .. 61, 69 .. 76)
  bool brassSection = false, electricBass = false, uprightBass = false, organ = false, brushes = false;
  double kicksPerBeat = 0, kickVel = 0, kickOnBeat = 0;  // the drum channel's 35/36: how many, how hard, on the beat
  int kitProgram = -1;    // the drum channel's kit as the file chose it (-1: none said)
};
const char* chooseKick(const KickSetup& s, std::string* why);
// The kit tuned for the piece (src/kittune.h), with its bass drum chosen: each setup's tuning (the
// bop kit, 12-14-18: rack tom F3, floor tom C3, the snare's heads Eb4 over Ab4, the 18" high with a
// towel), the whole kit then a semitone or two up or down where its notes sit better in the
// piece's harmony: pc[12] the notes' pitch classes (seconds sounding), bass[12] the bass's.
void planKit(const char* kick, const double pc[12], const double bass[12], std::string* why);
const char*& chosenKick();
double drumTrimDb(const char* inst);  // what is over +6 dB: the direct sound alone
const char* drumName(int gmKey);  // General MIDI's name of the key ("" outside 35 .. 87; 82 .. 87 are General MIDI 2's)

// The brush player's own swirls on a cymbal (-play, with the brushed snare:
// research/jazz_drums.md 5.7). Now and then, for a few bars, the drummer
// takes the right hand off the snare and swirls that brush on the ride (or
// a crash) while the left hand goes on circling on the snare: in quiet,
// sparse passages and ballads, leading into a phrase's or a section's end;
// two to eight bars; at most a few times in a piece; never on a cymbal the
// file strikes then (the swirl ends just before a stroke on it).
// These keys are not General MIDI's: they are what -play sends for it on
// the drum channel (with any kit but the Standard), held from the swirl's
// start to its end.
constexpr int kKeyRightHandAway = 124;  // the brushed snare's key 42: its right hand away
constexpr int kKeySwirlCrash = 125, kKeySwirlCrash2 = 126, kKeySwirlRide = 127;  // the cymbal's key 84: swirled
struct DrumPlanNote {
  double t;      // s
  int key, velocity;
  bool drum;     // on the drum channel (key: General MIDI's)
  Kit kit;       // (the drum channel's kit then)
};
constexpr double kMaxPlanBeats = 1e5;  // (14 hours at 120: the planners here and in src/sonplan.cc plan nothing for a file that says more)
struct DrumTempo { double t, beat, len; };  // from t (s), at `beat` quarter notes, a quarter lasts len s
// Shared tempo lookup and beat/time conversion helpers (guarding len > 0 and consistent before tempo.front()).
const DrumTempo* drumTempoAtTime(const std::vector<DrumTempo>& tempo, double t);
const DrumTempo* drumTempoAtBeat(const std::vector<DrumTempo>& tempo, double b);
double drumBeatAt(const std::vector<DrumTempo>& tempo, double t);
double drumTimeAt(const std::vector<DrumTempo>& tempo, double b);
double drumLenAt(const std::vector<DrumTempo>& tempo, double t);
struct CymbalSwirl {
  double on, off;      // s
  int key, velocity;   // a kKeySwirl* key
  int bar0, bars;      // (where: the bar it begins on, from 0, and how many)
  char in = '-', back = '-';  // (why there, and why back: m the melody again, c after a rare crash, r the melody rests)
};
// How much happens in the melody, by the beat (0 .. 1): its onsets (what begins from middle C up, a chord once) a beat, over
// the beat before to the two after: none to 0.4 a beat 0, 2 or more 1.
std::vector<float> melodyActivity(const std::vector<DrumPlanNote>& notes, const std::vector<DrumTempo>& tempo);
// The swirls for a song: its note-ons in time order and its tempo map. The
// same notes give the same swirls (the choice is seeded from them).
// PJ_SWIRL=0: none; PJ_SWIRL_MAX: at most this many.
// The brush goes from the snare to the cymbal and back where the owner hears it belong (2026-11-29): where the melody comes again, the
// bar after a rare crash, where the melody rests (PJ_SWIRL_MOMENTS, how much they weigh; 0: not asked);
// and only where not much happens in the melody (PJ_SWIRL_ROOM, the most of melodyActivity over it, 0.5; 1: anywhere).
std::vector<CymbalSwirl> planCymbalSwirls(const std::vector<DrumPlanNote>& notes, const std::vector<DrumTempo>& tempo, bool gs, double beatsPerBar = 4);

class DrumKit {
 public:
  // voices: strokes ringing at once on each instrument.
  // Live, the kit is the Brush kit unless told otherwise (liveKit, PJ_KIT).
  explicit DrumKit(const RoomSpec* room = nullptr, bool verbose = false, int voices = 4, Kit kit = Kit::kBrush, int program = -1);
  // A stroke on a drum key; false: nothing is built for it.
  bool noteOn(int gmKey, int velocity);
  void noteOff(int gmKey);
  void allOff();
  // 48 kHz stereo, added to what is in left and right.
  void renderAdd(float* left, float* right, int n);
  int resets() const;
  std::string describe() const;  // the instruments with their keys, and those of General MIDI's keys (35 .. 87) that are silent

 private:
  Kit kit_ = Kit::kBrush;
  int program_ = -1;
  struct Part {
    const Instrument* inst;
    std::unique_ptr<Calibration> cal;
    std::unique_ptr<Ensemble> ens;
  };
  std::vector<Part> parts_;
  int part_[128], key_[128];  // per drum key: its part (-1: none) and the key played there
  bool held_[128] = {};
  std::vector<float> l_, r_;
};

}  // namespace pajupilli
