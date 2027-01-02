// The double bass, and the whole bowed family on the same model (the violin, viola, cello, contrabass,
// fiddle, kontra: BassSpec holds what is each one's), as instruments of the program (-inst double-bass): the
// model (bass.h) behind the Tube and Performer interfaces, as the synth leads
// are (lead.h). One voice is one bass: its player takes up to four keys, one
// per string (the ensemble's pool is one voice).
#pragma once

#include <array>
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "stringtile.h"
#include "bass.h"
#include "performer.h"
#include "rng.h"
#include "bassplan.h"
#include "slurs.h"
#include "stops.h"
#include "streams.h"
#include "tube.h"

namespace pajupilli {

bool bowedBass(const Instrument& inst);  // -inst contrabass: the bow

class BassModel : public Tube {
 public:
  explicit BassModel(const Instrument& inst);
  Bass& bass() { return bass_; }
  // (BowPlayer::setLevelRide: the bow's own change of level given back, on everything the body sends out; eased over ~5 ms)
  void setRideGain(float g) { rideTo_ = g; }
  double testResponse() const override { return last_; }
  // The last n samples' side signal (left = out + side, right = out - side);
  // taken once: cleared for the next block.
  const float* takeSide(int n) override {
    sideOut_.assign(n, 0.0f);
    const int have = int(side_.size()), m = std::min(n, have);
    std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
    side_.clear();
    return sideOut_.data();
  }
  const float* takeDipole(int n, int k) override {
    dipOut_[k].assign(n, 0.0f);
    const int have = int(dip_[k].size()), m = std::min(n, have);
    std::copy(dip_[k].end() - m, dip_[k].end(), dipOut_[k].end() - m);
    dip_[k].clear();
    return dipOut_[k].data();
  }
  const float* dipoleAxes() const override { return axes_; }
  int dipoleParts() const override { return beam_[0] > 0 ? kDirParts : bass_.dipoleParts(); }  // (8 with the body's lobes: Bass::setLobes; 10 with the top's beam)
  const float* dipoleBeam() const override { return beam_[0] > 0 ? beam_ : nullptr; }
  bool faces() const override { return true; }
  const float* wentTo() const override { return reach_ > 0 ? went_ : nullptr; }
  void face(double yaw) override {  // (the rest axes and the beam's normal turned about the vertical: Tube::face)
    const float c = float(std::cos(yaw)), sn = float(std::sin(yaw));
    for (int k = 0; k < 3; ++k) {
      const float x = axes_[3 * k], y = axes_[3 * k + 1];
      axes_[3 * k] = c * x - sn * y, axes_[3 * k + 1] = sn * x + c * y;
    }
    const float x = beam_[2], y = beam_[3];
    beam_[2] = c * x - sn * y, beam_[3] = sn * x + c * y;
  }
  void vary(unsigned seat) override { bass_.vary(seat); }
  void seed(unsigned s) override { Tube::seed(s); bass_.seed(s); turnRng_.reseed(streamSeed(Stream::kStringsTurn, s)); }
  // (PJ_NOTE_SEEDS: the turning's noise drawn anew at a stroke: BowPlayer::strike)
  void noteSeed(unsigned v, unsigned t) { turnRng_.reseed(streamSeed(Stream::kBowNoteDraws, v, t, 3)); }
  void resetAir() override;
  // The player moves the instrument as it plays (PJ_STRINGS_MOVE, the scale; 0: held still; the owner, 2026-12-06:
  // "all string instruments move a little when played, cello and double base less -- but still some degrees"):
  // the body turns, and its directional parts (the dipoles and the modes' lobes) turn with it into the room. The
  // player's hints, each block: the place across the strings being played (0 the lowest .. 3 the highest; < 0: none
  // now), the loudness (0 .. 1) and the bow's direction (+1 down, -1 up, 0 none: a plucked note).
  void turnHints(double strings, double loud, int bow) {
    if (strings >= 0) tStr_ = strings;
    tLoud_ = loud, tBow_ = bow;
  }

 public:
  void process(float* out, int n) override;
 private:
  void controlStep() override {}
  float sample() override;
  void testClick(double impulse) override { bass_.click(impulse); }  // (Tube::testClick: the bridge's top, sideways)
  Bass bass_;
  float rideTo_ = 1, rideG_ = 1;  // (setRideGain)
  bool bowed_ = false;
  float last_ = 0;
  std::vector<float> side_, sideOut_;
  std::vector<float> dip_[kDirParts], dipOut_[kDirParts];
  float axes_[9];
  // (the motion: turnStep every kTurnStep samples sets the rotation's mixing of the first order's three parts, M_,
  // and of the second's five, D_; each sample moves them a step towards it, dM_, dD_)
  void turnStep();
  static constexpr int kTurnStep = 16;
  double turnScale_ = 0;  // (PJ_STRINGS_MOVE; 0: none)
  // (the body's place in the room with the player's sway, m: the owner, 2026-12-24, "make ... acoustic double bass, upright bass,
  // cello, all strings ... movable"; reach_: how far at the most to a side; PJ_BODY_MOVE=0: it only turns, as before)
  double reach_ = 0;
  float went_[3] = {0, 0, 0};
  struct TurnRange { double sway, swayT, nod, nodT, roll, lift, push; } tr_{};  // (degrees, s)
  Rng turnRng_{streamSeed(Stream::kStringsTurn)};  // (seed gives each voice its own)
  double sway1_ = 0, sway_ = 0, nod1_ = 0, nod_ = 0;  // (the body's slow sway, about the vertical, and nod, about across)
  double tStr_ = 1.5, tLoud_ = 0.5, roll_ = 0, lift_ = 0, push_ = 0;
  int tBow_ = 0, turnAt_ = 0;
  float M_[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, dM_[9] = {};
  float D_[25] = {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1}, dD_[25] = {};
  // The top's highs beamed forward along its normal (PJ_BODY_BEAM, the share of the highs; 0: none): two bands above
  // one-pole crossovers (bl_: their coefficients, bs_ their states), each its own order; beam_: the orders, then the
  // normal in the room now (turnStep turns it with the instrument); bk_: each band's scale (1: the power kept; 1 /
  // sqrt(2 n + 1), PJ_BODY_BEAM_KEEP=1: straight along the normal as before).
  float beam_[5] = {0, 0, 0, 0, 1};
  float bl_[2] = {}, bs_[2] = {}, bk_[2] = {1, 1}, bShare_ = 0;
  // The felt bank's spectral correction (PJ_BANK_FEEL_EQ; Bass's bank felt by the bridge moves the bridge's hill and,
  // on the cello and the bass, is heard at the feet: the owner, 2026-12-06, on feel 1, "nice and intense, but perhaps
  // it is spectrally already far from string instruments ... correcting for the spectral characteristics to stay more
  // true to the original"): eight peaking filters an octave apart, 125 Hz .. 16 kHz, the same on the sound heard all
  // round and on every directional part, so the long-term spectrum stays the approved one while the strings feel it.
  static constexpr int kEq = 8;
  bool eqOn_ = false;
  float eqB_[kEq][3] = {}, eqA_[kEq][2] = {};
  float eqS_[1 + kDirParts][kEq][2] = {};  // (transposed direct form II states: the whole, then each part)
  float eq(int ch, float x) {
    for (int k = 0; k < kEq; ++k) {
      float* st = eqS_[ch][k];
      const float y = eqB_[k][0] * x + st[0];
      st[0] = eqB_[k][1] * x - eqA_[k][0] * y + st[1];
      st[1] = eqB_[k][2] * x - eqA_[k][1] * y;
      x = y;
    }
    return x;
  }
};

// The bassist. A key is a string and a place on it: the highest string whose
// open note is not above the key (the low positions), or, if that string is
// held by another key, the next one down, higher up its neck. Velocity (remapped
// by the instrument's velocity row alone; the key's level row is the pull's
// strength on that key, PJ_BASS_KEYFORCE) is
// the pull's depth and the right hand's way: soft keys (up to 45) the thumb,
// then (to 72) the flat finger, the index's side along the string, then the
// stacked pull (index and middle as one), hard ones (from 100)
// the pull leaning a little outward (the string growls on the fingerboard).
// The slap (the pull turned fully outward, the string snapping back onto the
// ebony) is the bassist's choice, not the key's: slapNext(), from
// planBassSlaps. Fingertips in turn for fast notes. The hardness
// knob down: always the thumb; the air knob up: the outward pull at any
// velocity; the brightness knob is the place along the string. The joystick
// slides the stopping finger (sideways) and rocks it (forward: vibrato). The
// mute pad (pad 2) held: ghost notes; struck: a rake over three muted
// strings. A short note is stopped dry, a long one let go slowly. Keys above
// G4, to C6, are
// harmonics: natural ones of the open strings where there is one, otherwise
// a stopped note touched at its half, third or quarter. A soft key under a
// held one (the glide gesture of the other instruments: 45 or softer, and 30
// softer than the last) is played by the left hand alone on that string: a
// hammer-on or pull-off (up to two semitones) or a slide. Releasing a key
// stops its string with the left hand. Vibrato (its knob): the fingertip
// rocks on a stopped string, after a moment.
class BassPlayer : public Performer, public SlurringBass {
 public:
  explicit BassPlayer(BassModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool h) override;
  void seed(unsigned s) override;
  static double pluckPlace(double brightness);          // share from the bridge; -1: behind it
  // The next key is slapped (the pull turned outward, the string snapping back onto the board).
  void slapNext() { slapNext_ = true; }
  // (the next note a dead one: the left hand's fingers draped on the string, a woody thud, no pitch)
  void deadNext() { deadNext_ = true; }
  // (the next note no string's: a light thump of the hand on the body; a loud dead note)
  void thumpNext() { thumpNext_ = true; }
  // (-play) The left hand's ornaments (src/bassplan.h).
  void setOrnaments(const std::vector<BassOrn>& o) { orns_ = o; ornAt_ = 0; }
  static const char* pluckPlaceName(double brightness);
  // (PJ_BASS_KEYFORCE: the key's level, gmKeyDb, is the pull's strength on that key, not another
  // velocity; the stroke, finger and lean are the velocity's alone: BassPlayer::noteOn)
  bool voicesKeys() const override;
  void voiceKey(int midi, double db) override { keyDb_ = db, keyFor_ = midi; }

 protected:
  double keyDb_ = 0;  // (the next key's level, dB, voiceKey; for the key keyFor_)
  int keyFor_ = -1;
  int pickString(int midi) const;
  BassModel& m_;
  const int* open_;  // the open strings' notes, and the top of the stopped ones (the instrument's)
  int top_;
  int key_[4] = {-1, -1, -1, -1};      // the key on each string
  double since_[4] = {1e9, 1e9, 1e9, 1e9};  // s since its note began
  int lastVel_ = 64, lastString_ = -1;
  std::vector<BassOrn> orns_;
  std::size_t ornAt_ = 0;
  const BassOrn* ornNow(int key);
  struct Move { double in = -1; int s = -1, semis = 0; double glide = 0.01; };  // (the left hand's next moves: s to go, the string, its stop, how quickly)
  std::vector<Move> moves_;
  bool harm_[4] = {};  // a harmonic sounds on the string
  // The same note plucked again: the two as one gesture (bassinst.cc: BassPlayer::noteOn). The
  // last pluck's key and finger, the place in the pair (0 the first, 1 the second), and the
  // strings whose note has a quick, narrow vibrato of its own (the second's bloom).
  int lastMidi_ = -1, lastFinger_ = -1, pairPos_ = 0;
  bool vibSoon_[4] = {};
  double sinceAny_ = 1e9;  // s since the last pluck
  int hand_ = -1;          // where the left hand is (semitones above the open strings)
  double scoop_[4] = {};   // each note's slide into pitch (cents)
  bool rakeDown_ = false;
  int rakeNext_ = 0;
  double rakeClock_ = 0, rakeDepth_ = 0;
  VibWheel vibW_;  // the plucking player's left-hand vibrato (vibwheel.h)
  bool slapNext_ = false;
  bool deadNext_ = false;
  bool thumpNext_ = false;
  // The plan's joins (src/bassplan.h): a string whose key is up but which sounds on into the next note, how long yet (s); the
  // finger on its way to the next note, when (s; < 0: no).
  double pluckLength(int s, int semis) const;
  void letRing(int s);  // (the string that rang on for a join: its finger lifted)
  bool joins_[4] = {};
  double ring_[4] = {}, shiftIn_[4] = {-1, -1, -1, -1}, shiftSecs_[4] = {}, scoopIn_[4] = {-1, -1, -1, -1}, scoopSecs_[4] = {};
  double tapIn_[4] = {-1, -1, -1, -1}, tapDepth_[4] = {};  // (a slide's arrival: the finger stopping)
  int shiftTo_[4] = {}, scoopTo_[4] = {};
  double lastDepth_ = 0.004;  // (m, the last played note's pull; a dead note's is a share of it)
  int lastPlayed_ = 2;        // (and its finger: src/bass.cc)
  Rng rng_{777};  // (kept: src/rng.h)
  double urand() { return rng_.sym(); }
};

// The bassist's slaps, chosen from the score (src/midifile.cc, -play): a slap is how a bassist
// may say a strong note, now and then, not what a hard key is. After one, the next waits
// 2 to 16 bars (drawn each time, PJ_BASS_SLAP_MIN / _MAX); then the bassist takes a note
// that stands out: among the part's loudest quarter and loud in itself (velocity 86 as it
// arrives, about a file's 100), at least as loud as the rest of its bar and louder
// than the bar's median (a flat part: its bar's first strong note), not a harmonic (above
// G4), with time to ring (an eighth or more to the next note). Or an occasion (the owner,
// 2026-11-28: "perhaps bass slap could happen if there is a crash at the same time and forte or
// more in other accompaniment"): a crash cymbal struck with the note and the other parts at
// forte; then any note, after the shortest wait (2 bars). None where the tempo is under
// 100 quarter notes a minute (the owner, 2026-11-30; PJ_BASS_SLAP_BPM). PJ_BASS_SLAP=0: none.
struct BassSlapNote {
  long tick;
  int key, vel;
  bool crashForte = false;  // (a crash with it, the rest of the band at forte or more)
  double bpm = 120;         // (the tempo at it)
};  // (one part's note-ons, in time order)
std::vector<bool> planBassSlaps(const std::vector<BassSlapNote>& notes, int div, long barTicks, uint64_t seed);

// The same bass under the bow (-inst contrabass). One bow: a key is a stroke,
// down-bow and up-bow in turn; the key's velocity is the bow's speed (and a
// louder note is bowed nearer the bridge and pressed harder: the force
// follows the speed and the place, Bass::bowForce), and how it starts: a
// soft key eases in, a hard one (from 100) bites (martele). The bow has a
// length: a long note changes direction when it runs out.
//   - Keys overlapping (legato): one stroke, the left hand alone goes to the
//     new note (a finger down, or a short slide), on the same string while
//     it reaches, else the bow crosses to the next. Letting the new key go
//     with the old still held returns to it (a trill). A soft key under a
//     held one (the glide gesture): a portamento.
//   - Keys together (within 60 ms): a double stop, both strings bowed.
//   - Releasing: the bow lifts and the string rings on a moment under the
//     left hand (the release knob: longer).
//   - The joystick forward (or pad pressure): more bow, a swell within the
//     stroke; sideways: the stopping finger slides.
//   - The mute pad held: tremolo, the bow shaking at the tip.
//   - The brightness knob: the bow's place, from over the fingerboard's end
//     (sul tasto: soft, flute-like) to the bridge (sul ponticello: glassy,
//     all overtones). The air knob: its pressure, from the lightest that
//     holds the note (down: flautando, the note may whistle) to the heaviest
//     (up: pressed, rough). The hardness knob: the attacks.
//   - Vibrato (its knob): the fingertip rocks, coming in after a moment, its
//     speed and depth never quite even (performer.h: Vibrato).
//   - Keys above G4: harmonics, the finger lying lightly on the string.
//   - Every key bowed at once, a short key a short stroke, live as from a file (bowsShortKeys);
//     the pizzicato is asked for: the pizzicato section (setPizzicatoOnly) or the switch (CC 80,
//     setPizzicato), each key then plucked at once (BowPlayer::pizzKey). PJ_PIZZ_LIVE=1: live as
//     before 2026-12-05, a key let go within 100 ms plucked and every key 100 ms late for it.
class BowPlayer : public BassPlayer {
 public:
  void setBand(const SoundingSet* band, int self) override { band_ = band, bandSelf_ = self; }
  double tuning(int key) const override;
  explicit BowPlayer(BassModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool h) override;
  void seed(unsigned s) override;
  void vary(unsigned seat) override;
  // The director's cue: the left hand's own vibrato scaled, and when in the note it begins.
  void direct(const Cue& c) override {
    Performer::direct(c);
    vibDepth_ = 0;  // (not the knob's vibrato: the hand's own, scaled)
    vibScale_ = c.v[kCueVibDepth];
    vibDelay_ = c.v[kCueVibDelay];
    exposed_ = std::clamp(double(c.v[kCueExposed]), 0.0, 1.0), feeling_ = std::clamp(double(c.v[kCueFeeling]), -1.5, 1.5);
    // (a note given no vibrato only for being short: a string player shakes it all the same, a share of what it would
    // have had by the era (the owner, 2026-12-07: "string players often vibrate a note even if it is very short");
    // Baroque a hint, its passagework near plain. PJ_STRING_SHORT_VIB x; 0: as the director says)
    static const double kShortVib = knob("PJ_STRING_SHORT_VIB", 1);
    const int era = int(c.v[kCueEra]) - 1;
    const double share = era == 0 ? 0.25 : era == 2 ? 0.8 : 0.6;
    // (Baroque passagework plain: the vibrato an ornament of the longer notes; a note under half of the shortest that gets
    // one (an eighth at a quarter of 0.5 s), none. PJ_BAROQUE_RUN_VIB 1: as before 2026-12-09, a hint on them too)
    static const bool kRunVib = knob("PJ_BAROQUE_RUN_VIB", 0) > 0;
    const bool run = era == 0 && !kRunVib && c.v[kCueVibNear] < 0.5f;
    shortVib_ = c.v[kCueVibNear] > 0 && !run ? kShortVib * share * c.v[kCueVibWould] : 0.0;
    cueMute_ = c.v[kCueMute] > 0.5f;
    m_.bass().setMute(cueMute_ || ccMute_);
  }
  // Con sordino bridge mute via MIDI CC 67 / MusicXML (PJ_STRINGS_CC_MUTE=1; 0: ignored).
  void setMute(double x) override {
    static const bool kCcMute = knob("PJ_STRINGS_CC_MUTE", 1) > 0;
    if (!kCcMute) return;
    ccMute_ = x > 0.5;
    m_.bass().setMute(cueMute_ || ccMute_);
  }
  // Every key plucked (pizzicato strings): no wait, no bow, each key a pluck at once (pizzKey).
  // false: as the instrument's own. (PJ_PIZZ_OLD=1: as before 2026-12-03, only the wait taken
  // away: every key bowed.)
  void setPizzicatoOnly(bool on);
  bool pizzicatoOnly() const { return pizzOnly_; }
  bool plucking() const { return pizzOnly_ || pizzSwitch_; }  // (every key now a pluck)
  // The player's pizzicato switch (Performer::setPizzicato, CC 80): the keys from now on plucked at once
  // (pizzKey) as the pizzicato section's, or bowed again; a key let go the way it began.
  void setPizzicato(double x) override;
  // Col legno (CC 81, Performer::setColLegno): 1 tratto (the wood drawn: light, airy), 2 battuto (the wood struck).
  void setColLegno(double x) override { legno_ = int(std::lround(x)); }
  // The file's ride (Performer::setLevelRide; PJ_BOW_RIDE, the share of it the bow plays, 0.6 by ear; 0: the fader alone, as before
  // 2026-12-10). A file that writes its dynamics as expression at one velocity (a sequenced symphony: CC 11 27 .. 122 at
  // velocity ~110) had the bow play every pianissimo as a forte, turned down: near the bridge, the hard key's bite, no soft
  // landing (the owner, 2026-12-10: "in pianissimo and piano ... too much pressure on the string and the bow of violins is
  // too close to the bridge", "may sound a bit 'scratchy'"). The ride is played: each key at its velocity x the ride's
  // ratio, 0.1 .. 1.3 (and a held note's bow follows the ride as it moves), and the bow's own change of level given back by the
  // model's gain (PJ_BOW_RIDE_COMP, 1), measured per instrument (rideDrop).
  void setLevelRide(double db) override;
  void sforzandoBite(double hard) override { sfzBite_ = hard; }
  // What the two hands do now, for -out_mp4's tile (src/stringtile.h), read only.
  BassModel& model() const { return m_; }  // (-out_mp4's: src/keysvideo.cc)
  void handsNow(StringFrame* f) const {
    const Bass& b = m_.bass();
    f->hairAt = float(bowAt_);
    for (int s = 0; s < 4; ++s) {
      f->bowed[s] = on_[s] && land_[s] <= 0;
      f->harmonic[s] = harm_[s] || harmN_[s] > 1;
      f->place[s] = float(dist_[s]), f->length[s] = float(b.length(s)), f->cents[s] = float(aimCents_[s]);
      float re[6], im[6], w[6], sum = 0;
      b.modes(s, 3, re, im, w);
      for (int i = 0; i < 6; ++i) sum += w[i] > 0 ? (re[i] * re[i] + im[i] * im[i]) / (w[i] * w[i]) : 0.0f;
      f->swing[s] = std::sqrt(sum);
    }
  }
  static double bowPlace(double brightness);  // the bow's place, a share of the sounding length
  static const char* bowPlaceName(double brightness);
  // Double stops (src/stops.h, research/solo_or_section.md): two neighbouring strings under one
  // bow, its speed and its place shared, its weight shared between them (each string what it
  // needs, the arm's tilt favouring one a little, and wandering), the second string caught a few
  // ms after the first; three or four strings only for a moment, then the top two (the bow cannot
  // hold more). mode 0: none, every key as before (a section's seat plays one key; the orchestra
  // hit); 1: the director's planned chords only (-play, planNext); 2: also keys struck together
  // (within 60 ms) read as one chord and fingered as one hand stops it (-inst, live). Default 2.
  // (PJ_DOUBLE_STOPS=0: none anywhere, every key as before 2026-12-03)
  void setDoubleStops(int mode);
  // A section's player (vary): its place among the section's seats, two to a stand, for staggered bow changes; the
  // section's board, where each shows when its bow last changed (blockStart), shared by its players.
  struct TurnBoard { std::vector<double> last; };
  void stand(int index, std::shared_ptr<TurnBoard> board);
  void blockStart() override;
  // (-play) The director's plan for the next key (src/director.h planBowedChords): its string (-1:
  // the player's own choice), and whether it joins the strings sounding, in the same stroke (a
  // broken chord's upper notes; a second voice against a held note), rather than a slur.
  void planNext(int string, bool join) { nextString_ = string; nextJoin_ = join; }
  // The keys from now on as the nth natural harmonic of open string s, whatever key is given (a double bass tuning by its
  // flageolets: src/tuneup.h); s -1: as ever.
  void setFlageolet(int s, int n) { flagS_ = s, flagN_ = n; }
  // (-play) One string for a phrase (src/fingering.h: sul G, sul D ..., the director's or the score's): the key, when
  // it comes (a section's player a moment later), on string s (0 the lowest), slid into from the note before on that
  // string over `slide` s (0: the player's own shift), the bow lighter as the finger slides (PJ_SUL_LIGHT).
  void sulNext(int key, int s, float slide) {
    for (Sul& q : sul_)
      if (q.age > 0.6 || q.key == key) { q = {key, s, slide, 0}; return; }
  }
  // (-play) How the key, when it comes, is to be bowed (CC 85 and CC 83 on the channel, for the notes at their tick and after): a stroke of
  // kBowStrokes (0: the player's own), how deep (0 .. 1: a small gesture or the whole of it) and the phrase's energy there, -1 (spent, far from the bridge) .. 1 (its climax, near it, all the arm).
  bool portatoWaits(int key) const {  // (that key asked for as portato's next pulse, and still held)
    for (const Asked& q : asked_)
      if (q.key == key && q.stroke == 10) return key >= 0 && key < 128 && down_[key];
    return false;
  }
  void strokeNext(int key, int stroke, float depth, float energy) {
    for (Asked& q : asked_)
      if (q.age > 0.6 || q.key == key) { q = {key, stroke, depth, energy, 0}; return; }
  }
  // (-play) The next key is bent by the file's wheel while it sounds (read ahead: src/midifile.cc):
  // not on an open string, which no wheel bends (PJ_BOW_STOPOPEN).
  void bentNext() { bentNext_ = true; }

 private:
  // (setLevelRide: the ride as a ratio of the velocity now; each string's at its note's start; the bow's own fall of level
  // for a ride, measured: rideDrop)
  double rideR_ = 1, rideV0_[4] = {1, 1, 1, 1}, rideDb_ = 0;  // (rideDb_: the ride as last set, dB)
  int rawVel_ = 0;  // (the last key's velocity before the ride; 0: none yet)
  double ridePlayed() const;
  void bowOff(int s, double secs);
  void pluckTook(int st, int midi, int semis, int velocity);
  void turnBow();
  void keptClash(int s, int midi);
  void keptJudge(int s, int midi, bool shaken);
  double ringHold() const;
  std::string who() const;
  double sfzBite_ = -1;  // (sforzandoBite: the next stroke's bite's hardness, 0 .. 1; -1: none)
  // (sulNext: the planned keys waiting, by age in s; a slide under way on string slideS_: its time and length)
  struct Sul { int key = -1, s = -1; float slide = 0; double age = 1e9; };
  Sul sul_[8];
  // (strokeNext: the strokes waiting; the one in the hand and the energy, eased in; where the bow stands for them, octaves towards the bridge)
  struct Asked { int key = -1, stroke = 0; float depth = 1, energy = 0; double age = 1e9; };
  Asked asked_[8];
  int askedStroke_ = 0, stroke_ = 0;
  bool hooked_ = false;  // (the last note was a hooked pair's short one, or of a staccato in one bow)
  double askedEnergy_ = 0, energy_ = 0, strokePlace_ = 0, askedDepth_ = 1, depth_ = 1;
  int slideS_ = -1;
  double slideT_ = 1e9, slideDur_ = 0;
  bool turnAfterSlide_ = false;
  double standPhase_ = -1;  // (stand: where in its bow its strokes begin, a share; -1: drawn each stroke)
  std::shared_ptr<TurnBoard> board_;  // (stand: the section's; its seat on it)
  int standIdx_ = -1;
  unsigned noteVoice_ = 0;  // (seed: the voice, for PJ_NOTE_SEEDS)
  double clockS_ = 0, lastTurnS_ = -1e9;  // (the player's own time, s, and its bow's last change in it)
  double saveLen_ = -1;  // (bow economy: the stroke's planned length, s; -1: not known)
  // (the keys the plan put on a lower string than their own, per string (-1: none), evened by ear: src/sullevels_data.h;
  // the one waiting for its start; the instrument's row of the table, -1: none)
  int sulKey_[4] = {-1, -1, -1, -1}, sulPendKey_ = -1, sulPend_ = -1, sulInst_ = -1;
  bool takeSul(int midi, int& s, float& slide);
  double rideDrop(double db) const;
  void joinStop(int s);    // string s begins as one of a double stop (its landing, its share)
  void dropStop(int s);    // ... ends as one
  void tunePure(double bdt);  // a double stop's two notes tuned by ear against their partials' beating (PJ_DS_PURE)
  bool stopIntoned(int s) const;
  bool tunesJust() const;
  bool hearsBand() const;
  void justPair(int lo, int hi, double ear, double earMoved, double bdt);
  // (the notes heard lately, a key each, and the ratio a double stop takes among them: hearAround, pickRatio)
  struct Around {
    float level = 0, cents = 0;
  };
  std::array<Around, 128> around_{};
  double aroundT_ = 0;
  void hearAround(double bdt);
  void pickRatio(int lo, int hi, int* m, int* n) const;
  void intone(double bdt);    // a single stopped note held in tune by ear (PJ_BOW_PITCH_EAR): tone_
  void breakChord();       // more than two strings under the bow: after a moment, the top two
  bool joinKey(int midi, int velocity, int planS);  // a key joining the strings sounding (planNext)
  bool planOk(int s, int midi) const;
  void place(int& s, int midi, int& stopNote, int& harmonic) const;
  void start(int s, int midi, int stopNote, int harmonic, int velocity, bool newStroke);
  void lift(int s);
  int flagS_ = -1, flagN_ = 2;  // (setFlageolet)
  bool down_[128] = {};
  int order_[128] = {};        // when each key went down
  int clock_ = 0;
  bool on_[4] = {};            // the bow is on the string
  int vel_[4] = {64, 64, 64, 64}, harmN_[4] = {1, 1, 1, 1};
  int body_[4] = {64, 64, 64, 64}, curBody_ = 0;  // (the note's body velocity, bodyNext: the bow's speed let go to it after the attack)
  double bodyT_[4] = {1e9, 1e9, 1e9, 1e9};        // (s since that note's key)
  double speed_[4] = {}, dist_[4] = {0.1, 0.1, 0.1, 0.1};
  double heardT_[4] = {}, lean_[4] = {};
  int earOff_[4] = {}, earWay_[4] = {};  // (judgements in a row neither once nor twice a period, and the way tried: PJ_SLIP_EAR_OFF)
  int earN_[4] = {};  // (the ear's judgements since the stroke, the bow's change or the last setting going: PJ_SLIP_EAR_RECATCH)
  double reCatch_[4] = {-1e9, -1e9, -1e9, -1e9};
  double reShare_[4] = {};  // (its weight's share by the instrument and the key's velocity, as the catch's)  // (the stroke's time the string was set going anew, PJ_SLIP_EAR_RECATCH)
  double earRate_[4] = {}, earStep_[4] = {};  // (the ear's last judged rate and its last move, PJ_SLIP_EAR_TRY)  // the ear on the surface sound: its time listened, the lean (BassSpec::slipEar)
  unsigned heardN_[4] = {}, heardRel_[4] = {};  // releases heard; the string's count when last looked
  double sinceTurn_ = 1e9;  // s since the bow last turned where its hair ran out
  double strokeT_[4] = {};     // s since the stroke (or its last change of direction) began
  int dir_ = -1;               // the stroke's direction (the next one turns it)
  double travel_ = 0;          // how much bow is used (m)
  double bowLeft_ = -1;        // s left of the stroke as planned (kCueBowLeft; -1: not planned, the bow turns where it runs out)
  double bowSpeed_ = 0;        // the bow's speed lately (m/s, over ~0.1 s): what the rest of the stroke will take
  double bowAt_ = -1;          // where the strings touch the hair, m from the frog (-1: not yet; Bass::setBowAt)
  // Spiccato (the elastic bow's stage 2, PJ_SPICCATO): the last key's length if it was let go before the
  // next came (s; 1e9: held over), and whether this stroke was thrown.
  double prevLen_ = 1e9;
  bool spicc_ = false;
  double lastOn_ = 1e9;        // s since the last key
  double tremClock_ = 0, drift_ = 0, drift1_ = 0, tremor_ = 0, trem1_ = 0;
  double place_ = 0, place1_ = 0;  // the bow's place wandering (PJ_BOW_WANDER)
  double colour_ = 0;  // the director's colour (kCueColour) as the bow has it now: -1 towards the fingerboard .. +1 the bridge
  Vibrato vib_;
  // Pizzicato (the cello): keys wait this long (s; 0: no wait, no pizzicato); one let go
  // while it waits is plucked.
  struct Pending { int midi, vel; double age; bool on, pizz; int body = 0; };
  void strike(int midi, int velocity);
  void letGo(int midi);
  void due(double dt);
  double wait_ = 0, waitOwn_ = 0;
  // The pizzicato section's pluck (setPizzicatoOnly): a key plucked at once by the fingertip's
  // pad (the double bass: the jazz pull), and let go: the stopping finger lifts.
  void pizzKey(int midi, int velocity);
  void pizzLetGo(int midi);
  bool pizzOnly_ = false;
  bool pizzSwitch_ = false, pizzDown_[128] = {};  // (setPizzicato; the keys it plucked, let go as plucked)
  double pizzClock_ = 0, pizzAt_[128] = {};        // (s; when each was plucked)
  std::vector<std::pair<int, double>> pizzUp_;     // (keys let go while their pluck was under way, and when)
  // (a plucked stopped string: the finger's loss, begun once the pluck has left the finger: in s, at this rate (1/s))
  double pizzLossIn_[4] = {-1, -1, -1, -1}, pizzLoss_[4] = {};
  double vibScale_ = 1, vibDelay_ = 0, shortVib_ = 0;
  // (heard alone, kCueExposed, and how intense the line is, kCueFeeling: as cued, and as the hand has them, eased in)
  double exposed_ = 0, feeling_ = 0, exposedNow_ = 0, feelingNow_ = 0;
  double vibNatural() const;   // (the hand's own width in the first positions, cents each way, with the exposure's)
  double vibRateFelt() const;  // (the exposure's share of its rate, x)
  // (a Baroque bow, the director's era: its stroke's time and length, for the stroke's fall (PJ_BAROQUE_FALL); bowed so)
  double fallT_ = 1e9, fallLen_ = 0.5;
  bool baroqueBow_ = false;
  double baroqueHold() const;  // (how much of the Baroque hold: PJ_BAROQUE_HOLD on the Baroque bow, else 0)
  double bell_ = 0, strokeBell_ = 0;  // (strokeBell_: this stroke's, less under a slur: PJ_BELL_SLUR)
  double bellOld_ = 0;  // (the stroke's bell shape by the era: 1 Baroque, PJ_BELL_CLASSICAL Classical, 0 else)
  double handVib_[4] = {}, offT_[4] = {}, aimBase_[4] = {}; double handSince_ = 1e9;  // (each string's vibrato depth, s since its bow left, its pitch
                                                             // less the vibrato: the hand shaking on after the note)
  // The release (PJ_RELEASE_HAND, _ROLL, _VIBBIAS, _LHEASE: BowPlayer::lift): each string's note followed (its key, its
  // most force, the finger's press eased), the ear on it (under the bow: the releases counted from an anchor, the turns
  // of the tuned fundamental; after it: the first modes' last phasors, each mode's cents x energy and energy, and their
  // mean, cents) and what it keeps: the note as heard under the bow, the roll, the ring heard over 0.15 .. 0.3 s, its
  // overtones' own stretch (cents), the ear's finger, the bend as it was, the bow's time to leave
  struct Release {
    static constexpr int kModes = 6;
    int key = -1;
    bool listen = false, looked = false, have = false, anchor = false, heard = false;
    unsigned lastR = 0, anchorR = 0;
    double clk = 0, phi = 0, anchorT = 0, anchorPhi = 0;
    float zr[2 * kModes] = {}, zi[2 * kModes] = {};
    double c[2 * kModes] = {}, p[2 * kModes] = {}, heardC = 0, span = 0, ownT = 0;
    double bow = 0, forcePk = 0, ease = 0, drift = 0, own = 0, stiff = 0, ringTone = 0, ringBend = 0, ringRise = 0.02;
    double rest = 0;  // (the roll's target past its reach, cents: PJ_RELEASE_BIASREST)
    double e0 = 0;  // (the first modes' energy as the bow left: the ring's level against it, PJ_RELEASE_VIBNARROW)
    double cen = 0, cen1 = 0, cenP = 0, cenW = 0, cenAim = 0, cenMax = 0;  // (the hand's centre under the ring, PJ_RELEASE_CENTRE)
  };
  Release rel_[4];
  double ringOwn_[128] = {};  // (how the bridge and the body pulled each key's ring the last time it was let go, cents)
  bool ringSeen_[128] = {};  // (and whether it has been heard yet: PJ_RELEASE_GUESS)
  void releaseTrack(int s);
  void beginRelease(int s, double rise);  // (the bow leaves string s over `rise` s, on_[s] still set)
  double slurT_[4] = {1e9, 1e9, 1e9, 1e9};  // (since the string's key last changed under the finger, in the same stroke)
  double keyAge(int s) const { return std::min(since_[s], slurT_[s]); }
  void releaseHear(int s, double bdt);
  void releaseEase(int s, double force, double bdt);
  double releaseRing(int s, double own, double amp, double bdt);
  double ringNarrow(int s) const;
  double ringCentre(int s, double own, double amp, double bdt);
  // (the vibrato's turn timed to the note's end, PJ_RELEASE_VIBTIME: s to the planned lift (-1e9: not known), the speed's
  // share now, the turn aimed at (the odometer's) and whether it is chosen yet)
  double endIn_ = -1e9, vibSteer_ = 1, endAim_ = 0, endLate_ = 0;  // (endLate_: how late its lifts come, learned)
  bool endAimed_ = false;
  double vibEndSteer(double bdt);
  // A practised slur (src/slurs.h, read for the bow: the left hand's speed; the bow's speed,
  // pressure and place at the change; a crossing's overlap and the new string's pick-up).
  bool slurWay(int from, int to, int velocity, double sounded);
  SlurGesture gesture_;
  double pulseDepth_ = 0;    // (an asked portato's, 0: the director's)
  double sincePulse_ = 1e9;  // s since a portato's pulse (the same stroke, eased and leaned on again)
  // The strokes of 2026-12-07 (research/bow_landing.md): each string's stroke shape (1 detache lance, 2 porte) over its
  // note's length; s since a key was let go; the last note's own length; col legno; the keys before (fingered tremolo,
  // bariolage); this stroke kept in the bow's way (a staccato in one bow, a hooked stroke, a ricochet)
  double landed_[4] = {};  // (each string's landing this stroke, s: the ear waits it out, PJ_SLIP_EAR_LAND)
  int shape_[4] = {};
  double shapeLen_[4] = {};
  double shapeEnd_[4] = {};  // (when its ease at the end is over: the stroke's end, s from its start)
  double sinceOff_ = 1e9, lastOwn_ = -1;
  int legno_ = 0;
  int hist_[2] = {-1, -1};
  // (the finger kept down, PJ_BOW_KEEPDOWN: a string the bow left in a quick passage ringing on, its key, how long,
  // the hand's place then; the last keys' spacing; each string's key as last stopped)
  int kept_[4] = {-1, -1, -1, -1}, keptHand_[4] = {}, fingerKey_[4] = {-1, -1, -1, -1};
  double keptT_[4] = {}, lastIoi_ = 1e9;
  bool keptSlow_[4] = {}, keptOk_[4] = {};  // (a slow line's kept finger: waiting for the next key's judgement, judged)
  bool keepDown() const;
  bool keep(int s);
  void unkeep(int s);
  int pedalKey_ = -1, pedalN_ = 0;  // (an open string's pedal, PJ_BOW_PEDAL: its key, how many times it came)
  bool lastPedal_ = false;          // (... the last key was it)
  bool keepBow_ = false, rico_ = false;
  // (the director's palette for the phrase, kCueStrokes: whether stroke `bit` may be used; no director: every one)
  bool asks(int bit) const {
    const int m = cued_ ? int(cue_.v[kCueStrokes]) : 0;
    return m == 0 || ((m >> bit) & 1) != 0;
  }
  double sinceSlur_ = 1e9;  // s since a practised slur began (its string: lastString_)
  bool crossed_ = false;    // ... which crossed to another string
  // One of a section (vary): its stops this much off (cents), its bow's speed x and pressure +,
  // its vibrato beginning this much later (s).
  double seatCents_ = 0, seatSpeed_ = 1, seatPress_ = 0, seatVibDelay_ = 0;
  // (PJ_SEAT_NOTE_EAR: each section seat draws its own per-note pitch error and pulls it toward
  // the section mean over ~0.5 s; OrchestraReview Cello #11.)
  unsigned seatId_ = 0, seatNoteSeq_ = 0;
  double seatNoteCents_[4] = {};
  // ... and its bow: the share of the hair it uses before it turns, and (seated_) each stroke begun
  // somewhere else in the bow, so that a section's bow changes are staggered.
  double seatBow_ = 1;
  bool seated_ = false;
  Rng seatRng_;
  std::vector<Pending> pend_;
  // Double stops (setDoubleStops): the mode; the plan's next string and join; which strings are a
  // double stop's; s until the bow lands on each; each one's share of the weight (x its own force);
  // the shared bow's share in each string's speed and place (0 .. 1, gliding: a double stop's end
  // leaves the other string where it was); the arm's tilt wandering; s since the last chord began.
  int dsMode_ = 2, nextString_ = -1;
  bool nextJoin_ = false;
  // An open string's note to be bent or shaken (bentNext, the wheel off its middle at the key, the
  // director's vibrato on a long note): stopped on the next string down instead (place; PJ_BOW_STOPOPEN).
  bool bentNext_ = false, avoidOpen_ = false;
  mutable int stoppedOpen_ = 0;  // (how often: tests, PJ_BOW_LOG)
  bool ds_[4] = {};
  double land_[4] = {}, dsBal_[4] = {1, 1, 1, 1}, dsBlend_[4] = {};
  double dsTilt_ = 0, dsTilt1_ = 0, dsSince_ = 1e9;
  // (tunePure: each string's correction now and where it goes (cents), the key it was made for; the
  // pair's keys, low and high, and s since the pair was heard; the moment the ear has heard the beat)
  double dsPure_[4] = {}, dsPureTo_[4] = {};
  // (intone: each string's finger moved by ear (cents) and where it goes, the key it was made for, s listened, the
  // aim's cents summed over the listening (the bend asked, the finger's own aside), its steps; the releases' line
  // (n, sum t, sum k, sum t^2, sum t k) and the string's count when last looked; the hand's last correction a string)
  double tone_[4] = {}, toneTo_[4] = {}, toneT_[4] = {}, toneAim_[4] = {}, toneAimN_[4] = {}, toneReg_[4][5] = {}, toneMem_[4] = {};
  double toneLast_[4] = {-1, -1, -1, -1}, toneIdx_[4] = {}, toneOff_[4] = {};  // (a double stop's: the last period counted, its number, the worst release off it)
  // (a double stop's beating, felt: feelBeats. The fingers' part of it, cents; the pair; each string's reference phase, turns; each
  // of its overtones: both ways it swings through two poles, re and im, and its turning, a leaky sum)
  static constexpr int kFeelN = 16;
  struct FeltPartial {
    double z[2][4] = {}, re = 0, im = 0;
  };
  FeltPartial feelEar_[2][kFeelN];
  double feel_[4] = {}, feelAt_[2] = {}, feelT_ = 0;
  int feelLo_ = -1, feelHi_ = -1;
  void feelBeats(double bdt);
  // (the left hand's vibrato on a double stop: dsVibrato. Each string's share of its single note's width; how far off the beating
  // says the pair is, cents, < 0 not heard yet; its calm, 0 .. 1; the pair's age, s; the rate's share)
  double dsVib_[4] = {1, 1, 1, 1}, feelOff_ = -1, dsCalm_ = 0, dsVibT_ = 0, dsVibRate_ = 1;
  int dsVibLo_ = -1, dsVibHi_ = -1;
  void dsVibrato(double bdt);
  bool tonePractised_[4] = {};  // (a double stop's finger placed by practice: practisedPush)
  // (justPair: the orchestra, this part's channel; the ensemble's ear last seen; a string tuned in a pair, the open strings'
  // ring in its finger's place; the pair's upper note against its lower beyond the tempered, its aims, its own place)
  const SoundingSet* band_ = nullptr;
  int bandSelf_ = -1;
  unsigned dsBandVersion_ = ~0u;
  double dsEar_ = 0, dsRing_[4] = {}, dsStep_ = 0, dsAim_[2] = {}, dsHome_[2] = {}, dsBandAt_ = 0;
  bool dsHeld_[4] = {};
  double toneAimW_[4][4] = {};  // (the aim x t, x t^2, and t, t^2 summed: weighted as the ear hears, PJ_BOW_PITCH_EAR_MATCH)
  // (PJ_BOW_PITCH_EAR_LOUD: the instrument's sound under the chin, its power a block eased ~4 ms, and each string's aim
  // eased alike (the same lag); over the ear's window the aim x loudness x t, x t^2, the loudness x t, x t^2, the eased
  // aim x t, x t^2)
  double loudPow_ = 0, aimEased_[4] = {}, toneLoudW_[4][6] = {};
  double aimCents_[4] = {};
  int toneKey_[4] = {-1, -1, -1, -1};
  unsigned toneRel_[4] = {};
  int dsPureKey_[4] = {-1, -1, -1, -1}, dsPairLo_ = -1, dsPairHi_ = -1;
  double dsPairT_ = 0, dsHearAt_ = 0;
  // (its second listen: the meeting partials, the finger moving and how far; the strings' releases
  // counted and a line fitted through them, low and high: n, sum t, sum k, sum t^2, sum t k)
  int dsMover_ = -1, dsM_ = 1, dsN_ = 1;
  double dsG_ = 0, dsReg_[2][5] = {};
  double dsLastRel_[2] = {}, dsIdx_[2] = {};  // (the second listen's last period counted and its count: PJ_DS_PURE_STEADY)
  unsigned dsRelLo_ = 0, dsRelHi_ = 0;
  bool dsListened_ = true;
  bool cueMute_ = false, ccMute_ = false;
  StopHand stop_;
  Rng graceRng_{streamSeed(Stream::kBowGrace)};  // (PJ_BOW_GRACE's draws: seed() gives each voice its own)
  double graceT_[4] = {}, graceDist_[4] = {}, graceRoll_[4] = {};
  double fall_[4] = {};
  double catchT_[4] = {}, catchP_[4] = {};  // (PJ_BOW_CATCH: the start's extra weight that sets the string going, its time and amount)
  bool graceHeard_[4] = {};  // (the ear's leaning during the elegant start let go)  // (PJ_BOW_FINGERFALL: the finger's knock waiting for the bow to be set on, m)  // (each string's elegant start: its time, place, roll)
  Rng dsRng_{streamSeed(Stream::kBowDoubleStops)};  // (its own stream: a chord leaves the single notes' draws as they were)
};

}  // namespace pajupilli
