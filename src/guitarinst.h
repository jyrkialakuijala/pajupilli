// The guitars as instruments (-inst nylon-guitar, GM 25; steel-guitar, GM 26; clean-guitar, GM 28;
// muted-guitar, GM 29; overdriven-guitar, GM 30; distortion-guitar, GM 31; guitar-harmonics, GM 32,
// HarmonicsPlayer; the jazz guitar, GM 27, is jazzguitar.h): the model (guitar.h) behind the Tube
// and Performer interfaces, and
// the guitarist. An electric's pickups go into an
// amp (guitaramp.h): what is heard is the amp's speaker.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "guitar.h"
#include "guitaramp.h"
#include "gtrtune.h"
#include "handplan.h"
#include "jazzplan.h"
#include "performer.h"
#include "pluckhands.h"
#include "riffplan.h"
#include "rng.h"
#include "tube.h"
#include "vibwheel.h"

namespace pajupilli {

bool guitarInstrument(const Instrument& inst);
bool guitarHarmonics(const Instrument& inst);  // GM 32: the clean three-pickup solid-body played in harmonics
bool jazzGuitarInstrument(const Instrument& inst);  // GM 27: the laminated archtop (src/jazzguitar.h's player)

// Beyond the fingerboard (-reinstrument: a part written for another instrument; research/jazz_guitar.md 13.6). Over the top fret: a
// harmonic, the open string's (n = 2, 3, 4, 6, 8; 5 is 14 cents flat) or a stopped string touched at 1/n; where, how hard.
struct HarmonicSpot { int string = -1, fret = 0, n = 2; double where = 0.06, dig = 1; };
// (On string s as its n-th: false if there is none there; *cost: how awkward and weak.)
bool harmonicAt(const GuitarSpec& spec, int midi, int s, int n, double hand, HarmonicSpot* spot, double* cost);
GuitarSpec guitarSpec(const Instrument& inst);
// Which string of a strum lies on the beat (Strumming.md 11): 0 the first (as before), 1 the stroke's centre
// (PJ_GUITAR_STRUMANCHOR). strumAhead: how early a planned stroke's keys come in -play so the hand can land it so: the
// stroke's nominal centre with room to spare (s; 0: not moved). strings: those struck; way: +1 down, -1 up.
double strumAnchor();
double strumAhead(const Instrument& inst, int strings, bool bare, bool together, int way, double speed);
// The gesture: the pad laid on the node, the string drawn by a pick's edge (a natural harmonic) or the flesh (a touched one: the
// picking hand's own finger is on the node), neither quite where it should be. PJ_HARM_FLESH 0: both as points.
void harmonicGesture(Guitar& g, int string, int fret, int n, double depth, double from, double angle, double rise, double hold, bool nail, Rng& rng);
// Where a note of a part laid out beforehand is played (src/guitarfit.h).
struct FitPlace {
  double t = 0;
  int key = 0, midi = 0;         // (asked; played)
  int string = -1, fret = 0;     // (string -1: left out. The frets for the planner and its log: the player takes pitch less string)
  int n = 0;                     // a harmonic's number (0: none)
  int string2 = -1, fret2 = 0;   // a pinch's twelfth
  double glideTo = -1, glideSecs = 0;  // a glissando: the finger pressed on, to that fret
  double cut = 0;                // let go at (s; 0: as written; src/midifile.cc moves the file's own note-off there)
};
// (PJ_GUITAR_STRUMDEBUG, PJ_GHARM_DEBUG: a key asked for that no string sounds, and why.)
void guitarNotPlayed(const char* who, int key, const char* why);
bool harmonicSpot(const Guitar& g, int midi, const bool* avoid, double hand, HarmonicSpot* spot);
constexpr int kGuitarReachLo = 28, kGuitarReachHi = 108;
// The place for a key now (within 70 ms; null: none); *at moves on.
const FitPlace* placeNow(const std::vector<FitPlace>& places, size_t* at, int key);
constexpr double kPureFifth = 1.955;  // (cents over the tempered one)

class GuitarModel : public Tube {
 public:
  explicit GuitarModel(const Instrument& inst);
  Guitar& guitar() { return g_; }
  double testResponse() const override { return last_; }
  const float* takeSide(int n) override {
    sideOut_.assign(n, 0.0f);
    const int have = int(side_.size()), m = std::min(n, have);
    std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
    side_.clear();
    return sideOut_.data();
  }
  void resetAir() override;

 private:
  void controlStep() override {}
  float sample() override;
  void testClick(double impulse) override { g_.bodyClick(float(impulse)); }  // (Tube::testClick: the bridge, towards the top)
  Guitar g_;
  int nanSeen_ = 0;  // g_.nanResets() already answered with a resetAir()
  float strings();   // g_.sample(), with the tests' kick in and a caught NaN answered
  std::unique_ptr<GuitarAmp> amp_;
  float kAmpOut_ = 1;
  float last_ = 0;
  std::vector<float> side_, sideOut_;
  // (GM 27: the archtop's radiated sound mixed under the amp; its scale: Pa to the amp's units,
  // ~20 dB under it on a chord, A-weighted: research/jazz_guitar.md 2.5.)
  float kAcoustic_ = 0;
  static constexpr double kAcousticCal_ = 0.083;
 public:
  GuitarAmp* amp() { return amp_.get(); }
  // The riff guitarist's guitar and rig (research/riff_guitar.md): the frets in the strings' way (a
  // snapped string slaps back on them), the amp behind the cocked wah.
  void riff();
  // The piece's tuning and capo (src/gtrtune.h; the director's, or PJ_GTR_TUNING / PJ_GTR_CAPO): the strings rebuilt at it.
  void setTuning(const GuitarTuning& t);
  const GuitarTuning& tuning() const { return tuning_; }
  // The voice's own noises: the strings' click, the amp's hiss (src/rng.h: no two voices on one seed).
  void seedVoice(unsigned v) { voice_ = v; g_.seedVoice(v); if (amp_) amp_->seedVoice(v); }

 private:
  GuitarTuning tuning_;
  bool riffed_ = false;
  unsigned voice_ = 0;  // (seedVoice's, kept for a guitar or amp built again)
};

// The guitarist (research/guitars.md 7). MIDI gives notes; a guitar wants a
// string and a fret for each, and a hand to pluck them.
//   - Which string: every note that lies on a string (open or within the
//     frets) may go there; the one chosen is free, near where the left hand
//     already is (a hand spans four or five frets), low on the neck and open
//     where it can be. A chord's notes go to different strings, the low
//     notes to the low strings. A note under the lowest string
//     is moved up by octaves (-reinstrument: its octave and twelfth, pinched); one over the top
//     fret is a harmonic at its pitch where one lies free (PJ_GUITAR_HIGHHARM=0: none), else moved
//     down. Six notes at once at most, and one to a string: the rest is left out
//     (PJ_GUITAR_STRUMDEBUG tells which). A new note on a sounding string ends the old one.
//   - How plucked: notes that come together are one gesture: the thumb
//     takes the lowest (on the bass strings: more flesh, into the top), the
//     fingers the rest, a few milliseconds one after another from the bass
//     up (wider when soft and slow, nearly together when loud). Picking is
//     the guitar's own voice, and velocity is its colour as much as its
//     loudness: soft, the flesh of the fingertip alone (dark, round,
//     intimate); from the middle up a little nail and then more (crisp,
//     woody); at the hardest the nail knocks on the string as it takes it
//     (the clack: more of the upper middle, never metallic). The brightness
//     knob moves the hand along the string (towards the bridge: brighter).
//   - Strumming. When three or more strings are sounded within 60 ms,
//     one after another across the strings (or five or six at once, more
//     than thumb and fingers can pinch), the right hand is strumming, and
//     goes on strumming while such chords keep coming. Then the strings are
//     not plucked but caught by a hand passing over them, further from the
//     bridge, over the soundhole: it does not take a string first, so what
//     the string was still sounding rings on into the new stroke. The hand
//     crosses the strings at a nearly constant speed however loud the chord
//     is meant (7.5 ms from string to string): velocity is how deep the
//     fingers reach into the strings, the chord's as a whole (its notes'
//     mean) and much evened out: every string gets much the same of the one
//     stroke; going down the bass strings a little more, coming up the
//     middle strings, the highest spared. Flesh and nail together are broad and
//     soft on the string: a strum is warm, thick and velvety where a plucked
//     note is clear. Down (bass to treble) is the fingers' backs, the bass
//     strings struck fullest. Up (treble to bass) is the fingertip's pad:
//     rounder and darker still, lighter, and lighter again on the bass
//     strings it reaches last.
//     Chords that come all at once have no direction of their own: the
//     hand swings down and up like a pendulum whether it touches the strings
//     or not, so a chord one swing after the last goes the other way, two
//     swings after the same way again; with the song's beat known, a chord
//     on a beat is most often down, on the bar's first beat nearly always;
//     and where the last bar's pattern was clear, a small pull towards
//     playing this bar the same way.
//     A down stroke hardly disturbs what the strings still sound; an up
//     stroke's pad lies on them a moment and takes some of it. A strum never has the hard nail's sound nor its
//     knock, however loud: a nail is curved, and where picking meets its
//     stiff hollow side and edge, strumming meets its rounded back, which
//     flexes.
//   - The same note played again and again is never plucked the same way
//     twice. He hears how the repeats are meant (their spacing and how their
//     velocities change) and answers with the right hand: a note louder
//     than the last is a rest stroke, into the top and nearer the bridge
//     (weight and bite, without pulling harder); a softer one is taken
//     nearer the fingerboard on more flesh (round, flute-like); even ones
//     alternate fingers (a little more nail, a little less), and every third
//     has more flesh; the hand wanders between fingerboard and bridge from
//     one to the next, further when they come slowly, hardly in a fast run.
//   - When nothing else is happening, the left hand may warm a held note
//     with vibrato. It comes in once the note has sounded for 0.6 s with
//     nothing new played since (other notes within 150 ms of its start are
//     the same gesture); a little sooner (0.45 s) when the music has been
//     busy; later (0.9 s) and slower when it has been slow. In a MIDI
//     file the guitarist hears the band as well: another part's note near
//     this one (within an octave surely, an octave and a half as often as
//     not, two octaves never) is something happening too. How: the finger
//     pushes the string up along its fret and lets it back, five or six
//     times a second, so the pitch rises a few cents and returns (never
//     below the note). Mostly on the B and G strings, where the hand has
//     room; less on the high E (near the neck's edge) and the D; hardly on
//     the two lowest; more the higher up the neck, from about the fifth
//     fret (the string gives more there); never on an open string. Not
//     every note gets it, and each its own depth and pace. A new note ends it.
//     A note that comes by itself after a pause, with no other string held,
//     is one to make beautiful while waiting: the hand takes it where
//     vibrato is easy (the B or G string between the fifth and tenth fret,
//     never open), and it always gets it.
//   - With nothing else to do he also mends minor thirds: equal
//     temperament's is 16 cents narrow of the pure 6 : 5, and a finger can
//     only raise a note, so the upper note of a minor third (against another
//     string, or against what the band has just played under it) is pulled
//     up about 13 cents and held; not on an open string. So is the minor
//     seventh of a minor chord (its root and minor third sounding): it
//     belongs a pure fifth over that third, 18 cents above where the frets
//     put it, and is pulled up 17; a minor chord's major seventh 11 and
//     its major thirteenth 18; a major chord's ninth 4.
//     In a major chord of his own he pushes the root and the fifth up instead (13.7 and 15.6 cents), for
//     the third is 14 cents sharp and no finger lowers it: not with one of them open, a third of it
//     against another part's root or fifth.
//   - A key let go: the finger lifts off its fret, or the hand lies on the
//     open string: the note is damped. The sustain pedal lets everything ring.
// On an electric (research/electric_guitars.md 7) the same left hand, and a pick in the right:
//   - Single notes are picked down and up in turn while they come quickly (under 0.3 s apart),
//     down again after a rest; an up stroke a little lighter and the other way across the
//     string. Notes that come together are one sweep of the pick across the strings (6 ms a
//     string), down or up as the strumming hand swings (above).
//   - Velocity is how far the pick pushes the string (0.1-3 mm), at 11 cm from the saddle (the
//     brightness knob moves it: towards the bridge, brighter); a hard stroke a little nearer
//     the bridge and quicker off the pick.
//   - On the muted guitar (GM 29) the side of the picking hand lies on the strings 8-16 mm from
//     the saddle as each one is picked (8.1): the note thuds, its overtones soon gone,
//     its fundamental to -30 dB in about a quarter of a second; the harder the stroke the lighter
//     and nearer the saddle (an accent rings), now and then lighter by itself, never twice the
//     same. The pick strikes nearer the bridge (~6 cm).
//   - On the overdriven guitar the hands keep the strings not played muted, and a loud note held
//     alone (or in a dyad or power chord) sings: the player stands where the amp's sound comes
//     back in phase with it (feedback). From 0.12 s it holds (its modes below 2.5 kHz); at
//     1.2-2 s it blooms: a low note
//     into its octave or twelfth, a middle one swells or goes to its octave, a high one swells;
//     as long as the key is down (PJ_EGTR_FEEDBACK: 0 none, x the bloom; PJ_EGTR_BLOOM: 2,
//     how far it swells).
//   - Pitch bend is the left hand pushing: every fretted string of the last gesture bends
//     (PJ_GUITAR_CHORDBEND=0: its highest alone), open strings and harmonics stay; on steel and
//     nylon upwards only. A chord bent down on the undriven electrics (GM 28, 29) is a dive of the
//     bar: all six strings, each by its own stiffness (PJ_GUITAR_BAR, PJ_GUITAR_BARSPREAD). The fretting hand lifts off a released note and lies on the
//     string at once (an electric player mutes what is not playing).
//   - The riff guitarist (src/riffplan.h; by the part's verdict, with -play): bare fingers. The thumb's
//     side takes the three low strings (wide and soft), the index and middle snap the upper ones
//     outwards (they come back on the frets); a double stop is a pinch. A key let go, or the plan's
//     earlier end: the plucking fingers drop back on the strings (they stop within 30 ms, not 100).
//     The plan's dead hits: the left hand lying on the strings at the last shape, three or four of
//     them brushed by the fingers: a click with hardly a pitch. The plan's pulls: both fingers of
//     a double stop drag their strings sideways right after the attack, half let back.
//   - (research/jazz_guitar.md 13.12) The pick's two strokes: an up stroke throws the string as a down stroke does, the other way, as
//     loud; its edge rounder, its contact wider (darker, the partials made up by the depth; evened out in a quick run).
//     The pick stops a string still sounding as it touches it (PJ_GUITAR_PICKHOLD, x 1500 /s, steel 700; else a stroke adds to what is left by luck).
//     PJ_GUITAR_UP 0: along the top and lighter, as before (the pickup heard it 6-8 dB under a down stroke).
//   - A key let go: the finger lifts, the string its whole length again under fingers that lie on it (Guitar::letGo());
//     PJ_GUITAR_LETGO 0: damped alike at every mode. Not the riff fingers, not a strummed steel's.
//     The clean guitar's unplayed strings lie under the hands beside a single line (PJ_EGTR_IDLE, 1/s, 0: free).
//   - The right hand (src/handplan.h, with -play; Strumming.md): strumming, plucking with the fingers, or with a pick, as the part says.
//     Bare, each finger is its own: the thumb (wide flesh, further from the bridge, its force its own), the index, the middle (a
//     little stronger), the ring finger (narrower, nearer the bridge, -0.9 dB, a hair late, less even), the little one
//     only for a fifth string (-1.9 dB). PJ_GUITAR_FINGERS: x how far they differ. Steel and clean: the flesh and a little nail in
//     place of the pick (PJ_STEEL_BARE, PJ_EGTR_BARE: x their depth).
//   - With -play, a line's joins read beforehand (lineManner(), src/jazzplan.h): hammer-ons and pull-offs, half steps slid by
//     one finger, slides, scoops, chromatic runs glided; and which way the pick goes in a quick run. PJ_GUITAR_JOINS 0: none.
class GuitarPlayer : public Performer, public PluckingHands {
 public:
  void handsNow(PluckFrame* f) const override {
    stringsNow(m_.guitar(), Guitar::kStrings, f);
    for (int s = 0; s < Guitar::kStrings; ++s) f->down[s] = held_[s] || ring_[s] > 0;
  }
  bool withBar() const { return slide_; }
  void setRiff(const RiffPlan& plan);
  void setBeyond(bool on) { beyond_ = on; }
  void setPlaces(const std::vector<FitPlace>& p) { places_ = p; placeAt_ = 0; }
  void plainPicking() { hands1_ = 0; fingers_ = 0; }  // (bluegrass: as PJ_GUITAR_HANDS=0)
  // A bottleneck slide (a glass or metal bar laid on the strings, no fret under it): the line's notes reached by the
  // bar's continuous glide, scooped into from below, its vibrato both ways round the note, the winding's zing as it
  // moves (setSlide, the director's choice for the piece, PJ_GUITAR_SLIDE). A blues piece: the major chord's root and
  // fifth not pushed up round the sharp third (the blue third lies between minor and major, PJ_GUITAR_BLUESPUSH).
  void setSlide(bool on) { slide_ = on; }
  void setBlues(bool on) { blues_ = on; }
  void setHand(const HandPlan& plan) { hands_ = plan.strokes; handsAt_ = 0; if (!riff_) chucks_ = plan.ghosts; }
  // The notes the file's wheel bends (onset s, key; by onset): fretted, never on an open string (-play).
  void setBent(const std::vector<std::pair<double, int>>& b) { bentKeys_ = b; bentAt_ = 0; }
  void setPlan(const JazzPlan& plan) { plan_ = plan.strokes; planAt_ = 0; }
  void setTuning(const GuitarTuning& t);  // (src/gtrtune.h: the strings and the open keys the hand counts from)
  explicit GuitarPlayer(GuitarModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool h) override;
  // (-play: a key's level from the SoundFonts' table (gmKeyDb) as the stroke's depth on that key, its touch, nail and colour
  // the written velocity's: PJ_GUITAR_KEYFORCE, the nylon, steel and clean guitars)
  bool voicesKeys() const override;
  void voiceKey(int midi, double db) override { keyDb_[std::size_t(midi & 127)] = float(db); }
  void seed(unsigned s) override {
    rng_.reseed(streamSeed(Stream::kGuitarPlayer, s));
    m_.seedVoice(s);
    voice_ = s;
    heardRng_.reseed(streamSeed(Stream::kGuitarHeardVoice, s));
    heardAt_.fill(-1);
  }

 private:
  double ur();
  void play();  // the notes that came together: strings, frets, the hand
  GuitarModel& m_;
  Rng rng_{streamSeed(Stream::kGuitarPlayer)};
  // Whether a recent onset was heard: one draw per note and onset, the same each time it is looked
  // at. The first voice keeps its draws seeded by the note and onset; any other voice draws them from
  // its own stream, kept here per key, so that two guitars never share one (src/rng.h).
  unsigned voice_ = 0;
  Rng heardRng_{streamSeed(Stream::kGuitarHeardVoice)};
  std::array<double, 128> heardAt_ = filled128(-1), heardU_{};
  static std::array<double, 128> filled128(double v) { std::array<double, 128> a; a.fill(v); return a; }
  double heard(int q, double onset);
  std::array<float, 128> keyDb_{};  // (voiceKey's: each key's level, dB)
  double keyDepth(int key, int velocity) const;  // (that level as a factor on the stroke's depth)
  struct Asked { int midi, velocity; int key = -1; int pinch = 0; bool gone = false; };  // (key: the one asked for, where it is another; pinch: 1 the thumb's, 2 the finger's; gone: let go already)
  void notPlayed(int key, const char* why) const { guitarNotPlayed(inst_.name, key, why); }
  void tellStrum(int way, int strings) const;
  std::vector<Asked> asked_;
  bool beyond_ = false;
  std::vector<FitPlace> places_;
  std::size_t placeAt_ = 0;
  struct Gliss { bool on = false; double from = 0, to = 0, secs = 0.1, t = 0, last = 0; } gliss_[Guitar::kStrings];
  double pure_[Guitar::kStrings] = {};  // (a pinched fifth's cents over the tempered one)
  struct Due { double in; int string, fret; double depth, angle, nail, where; int strum; double clack, palm = 0, palmAt = 0.012; int how = 0; double dead = 0; int harm = 0; double slip = 0.00015, width = 0.0008, hold = 40; bool bare = false, touched = false; Guitar::Touch touch = {}; double stroke = 0; int finger = -1; };  // (finger: for -out_mp4)
  // (stroke: the depth before the key's evening (keyDepth), the strength the stroke gives it as heard)
  // (how: 0 as the guitar is played, 1 the thumb, 2 snapped, 3 a dead hit: `dead` 1/s, 4 let go, 5 its second tick, 6 hammered or pulled, 7 glided into)
  std::vector<Due> due_;
  // The right hand (src/handplan.h): the stroke now; the fingers (0 the thumb, the index, the middle, the ring, the little one):
  // which plucks this string, how long since each last did.
  const HandStroke* handNow();
  int finger(int s, int order, int count, bool line);
  std::vector<HandStroke> hands_;
  size_t handsAt_ = 0;
  double fingerAgo_[5] = {10, 10, 10, 10, 10}, hands1_ = 1, fingers_ = 1;
  int lastFinger_ = 0;
  int tremFinger_[Guitar::kStrings] = {};  // the finger that plucked each string last (a tremolo's turn)
  bool scaleRun_ = false;                  // the note before belonged to a quick scale
  int tremRound_ = 0, tremBefore_ = 0;      // (a tremolo's notes since the thumb's bass, and in the round before)
  double tremDrift_[4] = {};               // (dB: each finger's strength as it drifts in a tremolo or a scale)
  // The joins (the plan's): the strings that sound on past their keys (s yet), the fingers sliding.
  const JazzStroke* planned(int key);
  std::vector<JazzStroke> plan_;
  size_t planAt_ = 0;
  bool joins_[Guitar::kStrings] = {};
  double ring_[Guitar::kStrings] = {};
  struct Glide { bool on = false, even = false; double from = 0, to = 0, secs = 0.05, t = 0, last = -1e9; } glide_[Guitar::kStrings];
  int lineString_ = -1, lineKey_ = -1;
  // The let-go: what lies on each string (fret places), moving with a hand that shifts; the old way by `rate`.
  void letGo(int s);
  void release(int s, double rate);
  void shift(double frets);
  struct Let { bool on = false; int n = 0; Guitar::Rest r[3]; double fret[3] = {}, move = 0, t = 0, secs = 0, age = 0, tick = 0; } let_[Guitar::kStrings];
  double letgo_ = 1, up_ = 1;
  int note_on_[Guitar::kStrings];   // the MIDI note each string sounds (-1: none)
  bool held_[Guitar::kStrings] = {};  // its key still down
  double age_[Guitar::kStrings] = {};
  double hand_ = 2;                 // where the left hand is (fret)
  // The left hand's vibrato: how far it is in on each string (0 .. 1), its
  // phase, this note's own depth (cents) and rate (Hz); since the last note
  // was asked for.
  double vib_[Guitar::kStrings] = {}, vibCents_[Guitar::kStrings] = {}, vibHz_[Guitar::kStrings] = {};
  std::vector<std::pair<double, int>> bentKeys_;  // (setBent)
  size_t bentAt_ = 0;
  bool bentNow(int key);
  double wheelC_[Guitar::kStrings] = {};  // (the file's mod wheel's vibrato on each string now, cents: eased)
  VibWheel vibW_[Guitar::kStrings];  // each string's vibrato wheel (vibwheel.h)
  int fretOf_[Guitar::kStrings] = {};
  double sinceNote_ = 10, gapBefore_ = 10, vibrato_ = 1, pace_ = 0.6;
  int vibTick_ = 0;
  int lastMidi_ = -1, lastVel_ = 0, repeats_ = 0;  // the same note again and again
  // Strumming: the last strokes (how long ago, on which string), the run of
  // strings in one direction they make, and whether the hand is strumming
  // (and which way it went last: +1 down, from the bass strings to the treble).
  double strokeAgo_[3] = {10, 10, 10};
  int strokeString_[3] = {-1, -1, -1};
  double strumming_ = 0;
  int strumWay_ = 1;
  bool inRun_ = false;
  static constexpr int kSlots = 32;  // (sixteenths: a bar of up to eight quarters)
  double barBeats() const;
  int barSlot(double beat, int* bar = nullptr) const;
  void noteStrum(int way);
  void anchor(const HandStroke* hs, size_t due0);
  void chop();
  unsigned chopMask_ = 0;                  // (the strings of a stroke to be stopped by the palm as its keys are let go)
  bool chopped_[Guitar::kStrings] = {};    // (under the palm until struck again)
  static double anchorWeight(const Due& d);
  int thisBar_[kSlots] = {}, lastBar_[kSlots] = {}, bar_ = -100;  // the strums' ways by sixteenth, this bar and the last
  bool lastBarClear_ = false;
  double sameAsLastBar_ = 0.3, strumVel_ = 0.6;  // (the strums' velocity, evened over the last strings)
  double swing_ = 0.3, strumFree_ = 0.05;  // the strumming hand's swing from down to up (s); how often it goes against it
  double handSpeed_ = 1.4;  // across the strings (m/s)
  double mend_[Guitar::kStrings] = {}, pull_ = 1;  // a minor third's upper note pulled up (cents now)
  bool bent_[Guitar::kStrings] = {};
  // The electric's pick: which way it goes next (+1 down), and the string a pitch bend takes.
  bool electric_ = false, muted_ = false, driven_ = false, distorted_ = false;  // (distorted_: GM 31, driven_ too)
  // The steel-string acoustic (GM 26; research/steel_guitar_build.md 8.2): a flatpick as the
  // electric's, over the soundhole; its strums as measured; open strings left to ring.
  bool steel_ = false;
  bool slide_ = false, blues_ = false;
  double slidePos_[Guitar::kStrings] = {-1, -1, -1, -1, -1, -1};  // (the bar's last place on each string, for its zing)
  bool idleMuted_[Guitar::kStrings] = {};  // (steel: an unplayed string the hand lies on after the last key's release)
  // GM 31's palm on chugs: the last stroke's lowest note, its velocity, how long its key was
  // held (s; -1: still), how many strokes on that note so far; the knobs (palm rule, octave on a
  // power chord, the lead vibrato's width).
  int pmRoot_ = -1, pmVel_ = 0, pmRun_ = 0;
  double pmHeld_ = -1, chug_ = 1, octave_ = 1, wide_ = 1;
  bool octaveAdded_[Guitar::kStrings] = {};  // (that string's note the added octave: let go with its root)
  int pickWay_ = 1, bendString_ = -1;
  unsigned bendSet_ = 0;  // (the fretted strings of the last gesture: a chord bends as one, PJ_GUITAR_CHORDBEND)
  double kPalm_ = 5, kRelease_ = 25;
  // Feedback: whether each held string is being fed, its key's velocity, when it blooms (s).
  double feedback_ = 1, holdAt_ = 0.12, holdHz_ = 2500, bloomGain_ = 2, bloomAt_[Guitar::kStrings] = {};
  int fed_[Guitar::kStrings] = {};  // (0 not yet, 1 held, 2 bloomed, 3 the fundamental let go)
  int bloomK_[Guitar::kStrings] = {};
  int velOf_[Guitar::kStrings] = {};
  // The riff guitarist: the plan, where in it, the player's own clock on the song's (s); each
  // string's time to its early end (s; < 0: none) and its pull (cents).
  const RiffStroke* riffStroke(int midi);
  void riffTime(int n);
  bool riff_ = false;
  std::vector<RiffStroke> strokes_;
  std::vector<RiffChuck> chucks_;
  size_t strokeAt_ = 0, chuckAt_ = 0;
  double riffT_ = -1e9, kFinger_ = 160;
  double cutIn_[Guitar::kStrings] = {}, pullCents_[Guitar::kStrings] = {};
};

// GM 32, Guitar Harmonics (research/electric_guitars.md 2.6, 9): the clean three-pickup solid-body on its
// middle pickup (the neck pickup sits on the open strings' 4th-harmonic node), into the Twin.
// Every note is a harmonic, at the pitch written:
//   - Where: a natural harmonic if there is one (the open string touched at the 12th fret,
//     n = 2; the 7th, n = 3; the 5th, n = 4), the free strings first; else a touched
//     ("harp") harmonic, n = 2: the left hand stops the string 12 frets under the note (near
//     where it already is) and the right hand's index finger touches 12 frets higher; above
//     the 21st fret's octave n = 3, then n = 4; below E3 an octave up, above C8 an octave down.
//     The harmonic sounds what the string's n-th mode sounds: its stiffness makes it 0.1-3
//     cents sharp of n times the fundamental, and that is left as it is (as on a guitar).
//   - How: the fingertip on the node from just before the pick to 30-60 ms after (it kills what
//     is not a multiple of n), then lifted; the pick near the bridge, at the harmonic's own
//     antinode nearest it (never on its node), velocity its depth. A harmonic is weaker the
//     higher n is (the pluck's share of mode n, and the pickup's ear for it): the player digs
//     in for the 5th fret's.
//   - They ring past the key's release, as harmonics do. A string needed again at another fret
//     is damped first (4 ms; every note waits those 4 ms, so the timing stays even); after a
//     rest (1.5 s with no key down) the hand lies lightly on the released strings.
//   - Notes that come together are one sweep of the pick from the low strings up, 8 ms apart.
class HarmonicsPlayer : public Performer {
 public:
  explicit HarmonicsPlayer(GuitarModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool h) override { hold_ = h; }
  void seed(unsigned s) override { rng_.reseed((std::uint64_t(919) << 32) | s); m_.seedVoice(s); }  // (kept: src/rng.h)
  // Where pitch `midi` is played: string, fret, harmonic (false: nowhere; `taken`: strings in use).
  bool place(int midi, const bool* taken, int* string, int* fret, int* n) const;

 private:
  double ur();
  void play();
  GuitarModel& m_;
  Rng rng_{std::uint64_t(919) << 32};  // (as seed(0); 919 alone is a wind player's kept seed)
  struct Asked { int midi, velocity; bool gone = false; };  // (gone: let go already)
  void notPlayed(int key, const char* why) const { guitarNotPlayed(inst_.name, key, why); }
  std::vector<Asked> asked_;
  struct Due { double in; int string, fret, n; double depth, where, angle, rise, touch, off; };
  std::vector<Due> due_;
  int note_on_[Guitar::kStrings];      // the MIDI note each string sounds (-1: none)
  int fretOf_[Guitar::kStrings] = {}, nOf_[Guitar::kStrings] = {};
  bool held_[Guitar::kStrings] = {}, rested_[Guitar::kStrings] = {};
  double age_[Guitar::kStrings] = {};
  double hand_ = 5, sinceNote_ = 10, gap_ = 10, rate_ = 300, lift_ = 1;
  int pickWay_ = 1, shift_ = 0;
};

}  // namespace pajupilli
