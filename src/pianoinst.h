// PianoModel / PianoPlayer host behind Tube and Performer (piano.h):
// hosts grand-piano, bright-piano, upright-piano, honky-tonk, dulcimer, and
// (via HarpsichordPlayer) harpsichord / harpsichord-8 / harpsichord-full.
// One voice is the whole instrument: its player takes every key.
#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "performer.h"
#include "piano.h"
#include "rng.h"
#include "roll.h"
#include "tube.h"

namespace pajupilli {

// The grand's tuning (-tuning grand-piano;NAME): grand-piano-stretch (default, Precision Strobe's table),
// stretch-variable, railsback-4-2 (a piano-modelling forum study's curves), octaves-by-register, partials
// (the model's earlier 2:1 / 6:3), tet12 (no stretch), or meantone, kirnberger3, neidhardt, lehman
// (over the partials' stretch). False: no such tuning.
bool setPianoTuning(const std::string& name);
const char* pianoTuningName();
// The grand's tuning of a key against equal temperament (cents; 0 for the tunings set by partials or a temperament).
double pianoTuningCents(int midi);
// How a piano or harpsichord that has been built in this process is tuned (cents against equal temperament: its stretch,
// its temperament, a maqam), by its own strings as designed; 0 for what is not one, has not been built, or lacks the key.
double pianoKeyCents(const Instrument& inst, int midi);
void pianoKeyTable(const Instrument& inst, const PianoDesign& d);  // (its table from its design: the electric grand's, built apart)
// -hammer_pos X: where the grand's hammers strike, a share of the string's length from its far end
// from the bridge (default 0.125).
void setPianoHammerPos(double share);
// The piece's strike place in the grand's middle register, 1/n (the director's, by the key and mode: PJ_PIANO_STRIKEMODE;
// 0: none, the common place or PJ_PIANO_MIDSTRIKE). Set before the piece plays.
void setPianoPieceStrike(double n);
double pianoPieceStrike();
// The grand's strike log (the owner, 2026-12-07: "as keys are pressed for grand piano -- print out the piano keys and which
// hammer position was chosen for the key at key down"): at each key down one line to stderr, "grand C4 v64 strike 1/10
// planned". PJ_PIANO_STRIKELOG 1: on everywhere, 0: off; unset: on when playing live, off in renders. Live (src/live.cc
// calls this once, before the audio starts): the lines queued lock-free by the audio thread and printed by a thread of
// their own, so a print never holds up a period.
void startPianoStrikeLog();

bool grandPiano(const Instrument& inst);  // -inst grand-piano, upright-piano: a PianoModel (among the string instruments)

class PianoModel : public Tube {
 public:
  explicit PianoModel(const Instrument& inst);
  Piano& piano() { return piano_; }
  double testResponse() const override { return last_; }
  // The last n samples' side signal (left = out + side, right = out - side:
  // the microphones over the bass and the treble strings); taken once.
  const float* takeSide(int n) override {
    sideOut_.assign(n, 0.0f);
    const int have = int(side_.size()), m = std::min(n, have);
    std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
    side_.clear();
    return sideOut_.data();
  }
  void resetAir() override;
  void seed(unsigned s) override {
    Tube::seed(s);
    piano_.seedVoice(s);
    // (each piano in the render its own breath and foot)
    breathRng_.reseed(streamSeed(Stream::kPianoBreathVoice, s));
    footRng_.reseed(streamSeed(Stream::kPianoFootVoice, s));
    tickRng_.reseed(streamSeed(Stream::kPianoTick, s));  // (voice 0 as before: its instance 0)
  }
  // With an orchestra (-play): no microphones on it, the board's regions heard through the hall.
  // (The hammers and the action speak above the soundboard, which stands between them and much of
  // the hall: only part of their direct sound reaches it, PJ_PIANO_HALLACT, 0.5; the close
  // microphones, over the strings, take it whole.)
  void concertHall(bool on);
  float actionShare() const { return hallAct_; }
  bool inConcertHall() const { return static_cast<const Piano&>(piano_).hallSound(); }
  // Of the sound's power, the share the board sends into the room unmiked (the rest the close
  // microphones'): 1 in the concert hall, else by -piano_close (PJ_PIANO_CLOSE_DB).
  double boardShare() const { return inConcertHall() ? 1.0 : hallShare_; }
  // The grand's board as regions at their places (Piano::keepRegions; across: the bass at the
  // listener's left, as the player sees it; along the strings: the tail away), the rest of its
  // sound at the middle: the last part. PJ_PIANO_PARTS=0: one point.
  int parts() const override { return partPlace_.empty() ? 0 : int(partPlace_.size()) / 3; }
  const float* partPlaces() const override { return partPlace_.empty() ? nullptr : partPlace_.data(); }
  const float* takePart(int n, int j) override;
  // The action's own knock at a stroke, heard through the air (the key's front on its felt
  // punching, the hammer's shank, the wood of the action): a few wooden resonances (~250 Hz ..
  // 2 kHz, gone in 10-25 ms), ~ the hammer's speed^1.5, from the quarter of the keyboard the key
  // is in (the front region of the board over it, for the room). Under the strings in the middle
  // of the keyboard; in the top octave much of the note: its thunk. (PJ_PIANO_ACTION: how loud.)
  void actionKnock(int key, double hammerSpeed);
  // The pianist's left foot on the floor (Pocket.md 1.5): strength 0 .. 1. A stamp: the flat sole and the leg's mass,
  // the heel and then the ball 7 ms after, a contact of 11 ms, the stage floor's low modes (62, 88, 128 Hz) and little above. A tap:
  // the heel down, the ball and then the toes 9 ms after, light, a contact of 2 ms: the boards (210 Hz .. 1.2 kHz) and the
  // sole's click (1 .. 4 kHz, gone in 8 ms). Kinds 1 the tap, 2 the flat stamp; Monk's rocking right foot: 3 the ball (and tip) on 1 and 3,
  // 4 the heel on 2 and 4 (the heel's hard block, one contact of 5 ms, under the stamp, a sharper knock).
  // The ball's and the toes' strokes differ by how the sole meets the floor (the owner: "slap vs. tap"): flat, all of it at
  // once, a slap (the boards driven, a broad burst of 0.5 .. 5 kHz, 5 ms); on its side first, a tap (the edge's tick,
  // narrow, a ring of the sole at 1.1 .. 2.6 kHz, the rest rolled down 5 .. 14 ms later, soft). The foot's roll drifts
  // from stroke to stroke and now and then changes altogether (PJ_FOOT_ROLL: how much, 1).
  // Its loudness is the piano's of the last seconds, usually 15 dB under (PJ_FOOT_DB; the owner: "never exceed", "usually like
  // -15 db under"), 1.5 dB either way by its strength: even, under the music (scaled to the last 40 ms it varied by 15 dB: "not even enough"). PJ_FOOT_SOLE 1: leather, 0: rubber (no click).
  void foot(int kind, double strength);
  // A breath through the nose and the mouth, `secs` long: in (brighter, rising) or out (darker, falling). Its
  // level: PJ_BREATH_DB, -60, under a forte of the piano (breathing 10 .. 25 dB SPL against a piano's 60 .. 100).
  void breath(bool in, double secs, double strength);

 private:
  static constexpr int kActBands = 4, kActModes = 4;
  float actRe_[kActBands][kActModes] = {}, actIm_[kActBands][kActModes] = {};
  float actC_[kActBands][kActModes] = {}, actS_[kActBands][kActModes] = {}, actD_[kActBands][kActModes] = {};
  bool actOn_ = false;
  static constexpr int kFloorModes = 7;
  struct Contact { double t = 1e9, at = 0, len = 0.01, force = 0, click = 0; double edge = 0; bool tap = false; };  // (t: s since the foot came; its contact at `at`)
  Contact sole_[4];
  int soleNext_ = 0;
  float flRe_[kFloorModes] = {}, flIm_[kFloorModes] = {}, flC_[kFloorModes] = {}, flS_[kFloorModes] = {};
  float clickEnv_ = 0, clickD_ = 0, clickLo_ = 0, clickHi_ = 0, clickHiA_ = 0, clickLoA_ = 0;
  bool footOn_ = false;
  double roll_ = 0.4;  // (0 flat .. 1 on its side)
  float soRe_ = 0, soIm_ = 0, soC_ = 0, soS_ = 0;  // (the sole's edge, ringing)
  float loud_ = 0;  // (the piano's power, smoothed over 4 s: the foot's strokes are scaled to it)
  double brT_ = 1e9, brLen_ = 1, brAmp_ = 0;
  bool brIn_ = true;
  float brLo_[2] = {}, brHi_ = 0;
  Rng breathRng_{streamSeed(Stream::kPianoBreathVoice)};  // (seed(): by the voice)
  float breathSample();
  Rng footRng_{streamSeed(Stream::kPianoFootVoice)};  // (seed(): by the voice)
  float actGain_ = 0, hallAct_ = 1, blendAct_ = 1;
  float trim_ = 1;  // (the instrument's strings x this: level kept through the physics review of 2026-12-18)
  float airLpGain_ = 1, airLpA_ = 0;
  float airLp_ = 0;  // (the air's pressure under the high-pass of the case's open underside: its low-passed part)
  double hallShare_ = 0;
  // The top keys' hammer tick: the hard felt on a short, thin string, a faint hiss of high,
  // inharmonic overtones gone in a few ms (above ~4 kHz; from D6, fully from E7).
  float tick_[kActBands] = {}, tickD_ = 0, tickHp_[kActBands][2] = {}, tickA_ = 0;
  Rng tickRng_{streamSeed(Stream::kPianoTick)};
  // The top keys' thump as pearls: resonances on the note's subharmonics (an octave, two and
  // three below), round and short, from C5, fully from C6, in place of the wooden knock's highs.
  static constexpr int kPearls = 8, kPearlModes = 3;
  struct Pearl { float re[kPearlModes] = {}, im[kPearlModes] = {}, c[kPearlModes] = {}, s[kPearlModes] = {}; int band = 0; bool on = false; };
  Pearl pearl_[kPearls];
  int pearlNext_ = 0;
  float pearlGain_ = 0;
  std::vector<float> partPlace_, partOut_;
  std::vector<std::vector<float>> part_;
  float treble_ = 0, trebleA_ = 0, trebleM_ = 0, trebleS_ = 0;  // (the honky-tonk's lifted highs)
  float eqG_[2] = {}, eqA_[2] = {}, eqM_[2] = {}, eqS_[2] = {}, eqR_[Piano::kRegions][2] = {};  // (the pianos' mild lift of the highs: two shelves)
  float air_ = 0, airA_ = 0, airM_ = 0, airS_ = 0;              // (... and its top)
  float lpB_[3] = {}, lpA_[2] = {}, lpZm_[2] = {}, lpZs_[2] = {};  // (... rolled off: no hiss)
  bool lpOn_ = false;
  struct Box {  // (the closed case's air: three round trips)
    static constexpr int kMax = 2048;
    float line[3][kMax] = {};
    int pos[3] = {};
    float lp[3] = {};
  };
  Box boxM_, boxS_;
 public:
  void process(float* out, int n) override;
 private:
  float box_ = 0, boxFb_ = 0, boxLp_ = 0;
  int boxLen_[3] = {2, 2, 2};
  void controlStep() override {}
  float sample() override;
  void testClick(double impulse) override { testDp_ = impulse * fs(); }  // (Tube::testClick: middle C's bridge point)
  float footSample();
  Piano piano_;
  float last_ = 0;
  std::vector<float> side_, sideOut_;
};

// The pianist. A key throws its hammer: the velocity is the hammer's speed
// (0.35 m/s at the softest to over 5 m/s; the dynamics control scales it),
// and lifts its damper; releasing it lets the damper down, unless the
// sustain pedal is held: the pedal lifts every damper, so all the strings
// ring along with what is played. The brightness knob is the hammers'
// voicing (down: soft felt, mellow; up: hard felt, bright); the hardness
// knob adds to it.
class PianoPlayer : public Performer {
 public:
  double bendCents() const override { return 0; }  // (a piano has no bend)
  explicit PianoPlayer(PianoModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool h) override;
  void sustainPedal(int cc) override;
  // (-play) The next release's speed at the dampers (m/s), as the player chose it for the music
  // (an on/off pedal: how hard the foot lets go there); taken by that release.
  void planRelease(double speed) { plannedUp_ = speed; }
  // (-play) The next release is the song's last, or goes into a silence: the foot comes up as gently
  // as it can, the dampers laid on over PJ_PIANO_LASTPEDAL seconds (1.5; 0: as any other).
  void planGentleRelease() { lastUp_ = true; }
  void seed(unsigned s) override {
    rollRng_ = Rng(streamSeed(Stream::kDulcimerRoll, s));
    pedalRng_ = Rng(streamSeed(Stream::kPianoPedal, s));  // (voice 0 as before: its instance 0)
  }
  static double hammerSpeed(double velocity, double dynamics, double top = 5.35);  // m/s (velocity 1 .. 127)
  // The half pedal's law, the grand's (PJ_PIANO_HALFPEDAL, _HALFLO 38, _HALFHI 76), shared by every piano whose
  // pedal lifts the dampers on a rail (the electric grand's too): from the sustain controller cc, the share of the
  // dampers' weight the rail carries (0 .. 1, Piano::damperCarry), and whether they are lifted clear (cc >= hi).
  // carry(): the contact's share while the felts still touch; 0 again once they are clear, when there is no contact to
  // carry: lifted() says which. 0 <= lo < hi <= 127 (halfPedal() holds the knobs to it).
  struct HalfPedal {
    double lo, hi;
    double carry(int cc) const { return cc >= hi ? 0.0 : std::clamp((cc - lo) / (hi - lo), 0.0, 1.0); }
    bool lifted(int cc) const { return cc >= hi; }
  };
  static const HalfPedal& halfPedal();
  void foot(int kind, double strength) { m_.foot(kind, strength); }
  void breath(bool in, double secs, double strength) { m_.breath(in, secs, strength); }
  // The soft pedal (CC 67): a grand's una corda; an upright's moves the hammers nearer (a softer blow, the
  // same felt and strings).
  void softPedal(int cc);
  void setMute(double x) override;
  // The sostenuto (CC 66; PJ_PIANO_SOSTENUTO=0: ignored as before): pressed, it catches the dampers of the keys down
  // at that moment (with the sustain pedal down, every damper: all are up) and holds them up until it is let go; the keys
  // played after it are damped as usual.
  void sostenuto(int cc);
  // (-play) The next note's strike place in the grand's middle register, 1/n at full share (the per-note choice:
  // PJ_PIANO_STRIKENOTE, src/pianostrike.h); taken by that note.
  // `why`: the plan's reason (NoteStrikes::why), for the strike log.
  void strikeNext(double n, char why = 0) { strikeNext_ = n, strikeWhy_ = why; }

 private:
  int fold(int midi) const;
  double pedalMoved(bool h);
  PianoModel& m_;
  bool down_[Piano::kKeys] = {};
  bool held2_[128] = {};  // (the MIDI notes held: two an octave apart may be one key of a smaller compass, fold())
  bool sost_[Piano::kKeys] = {};  // (the dampers the sostenuto holds up)
  bool sostDown_ = false;
  // (the pedal: its controller's last value and when it came (s), the time now, the speed it
  // gave, whether it is down, the draws for each release's own speed)
  int pedalCC_ = 0;
  double pedalT_ = -1, nextSpeed_ = -1, plannedUp_ = -1;
  bool pedalDown_ = false, lastUp_ = false;
  double landLoud_ = 1;  // (the dampers' landing x this: half pedal, the share of their weight on the strings)
  Rng pedalRng_{streamSeed(Stream::kPianoPedal)};
  int lo_ = 0, hi_ = 127;
  bool held_ = false;  // the sustain pedal, as last told (printed when it changes)
  double t_ = 0;       // the player's clock (s)
  double nearer_ = 0;  // (an upright's soft pedal)
  double strikeNext_ = 0;  // (the next note's strike place, 1/n; 0: the piece's)
  char strikeWhy_ = 0;     // (... and why, for the strike log)
  double strikeN_[Piano::kKeys] = {};  // (each key's strike place as last set, 1/n; 0: as built)
  // (the hammered dulcimer's tremolo on a long note, src/roll.h: the roll, its first stroke's velocity, its draws)
  MalletRoll roll2_;
  double rollVel_ = 0;
  Rng rollRng_{streamSeed(Stream::kDulcimerRoll)};
};

}  // namespace pajupilli
