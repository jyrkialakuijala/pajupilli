// Polyphony: a pool of flutes (each its own model and player) that the keys are
// dealt to. A heuristic guesses how many lines are being played:
//   - keys struck together (within kChord) are a chord: one flute each;
//   - a key pressed while another is held is a slur on that flute (as with one
//     flute), unless more lines are expected than flutes are holding keys;
//   - keys held together on one flute longer than kSplit (100 ms) are separate
//     lines: each older note moves to a free flute from the pool, which takes
//     it up afresh;
//   - the number of lines expected is the most seen lately, and drops back
//     after kForget seconds with fewer.
// A new line goes to the free flute that played nearest in pitch and most
// recently, so lines keep to their flutes. With one flute this is exactly the
// single-flute behaviour.
//
// An ensemble (a mixed pool: by default bass, alto, two flutes and piccolo):
// each instrument plays only its own range: a note no free instrument
// reaches takes the nearest busy one that does (never another an octave off).
// A note goes where it sits comfortably (the piccolo's top fifth and the others' strained tops cost
// more; the flutes lead when several fit); a chord is dealt as a whole, low
// notes to low instruments, without voices crossing (keys struck together
// within kChord may move to a better instrument as the chord arrives); a line
// keeps to its instrument.
//
// Tuning: flutes sounding together move a few cents off equal temperament
// towards just intervals (their overtones meet instead of beating), each by
// ear with its lips. Every pair asks for its interval's nearest simple ratio
// (fifth 3/2 +2 c, major third 5/4 -14 c, minor third 6/5 +16 c, ...), the
// simpler and closer the harder; a least-squares solve gives each flute its
// offset. Notes younger than 150 ms are still being placed: if they are fewer
// than the notes already sounding, those stay where they are and the young fit
// them (the chord does not slide, a progression does not drift); if they are
// as many or more (a chord struck or rolled, a new chord over one held note),
// they are placed together with their mean on equal temperament, and the
// older minority moves to fit them. Solved when the sounding set changes, and
// every 100 ms while it does not: the notes heal towards 0 c (time constant
// 3 s, PJ_JIHEAL), as far as their intervals let them; a note alone, or with
// no harmonic reason to be off, ends at 0 c.
//
// The winds by ear (-play; src/windear.cc, research/fretless_bass.md 7.6): a brass or reed part
// (the trumpets, the horn, the trombone, the tuba, the brass section; the saxes, the oboe, the
// English horn, the bassoon, the clarinet, the duduk, shawm and shehnai; not the free reeds, nor
// synth brass) also tunes each held note to what the rest of the band sounds (src/band.h), as the
// fretless bass does: its own partials (brass 1/sqrt(k) to 2 kHz, the reeds 1/k, the clarinet's
// evens weak) against every other note's template, followed by its weight w as w / (w + 0.0005),
// within +-15 c, a change under 3 c let be, the lips at most 0.2 c/ms (no change quicker than 0.1 s:
// slower than the fretless finger), back to 0 c in ~3 s with nothing to
// hear; landed on at once on a new note, heard again when the band changes and every 50 ms. Each
// voice's band pull b is where its "equal temperament" lies in the section's own solve (above):
// its anchor, the young notes' mean, the top note's pull and the healing lie on b instead of 0 c
// (a note already sounding is anchored where it was, moved by as much as its pull has moved since),
// the pairs asking for their just intervals as before; so the section's just intervals and the
// band's pull are solved together, a pull that moves 1 c asking for a solve. A single voice plays b.
// A lone brass player sets its lips for it (as for the pitch wheel: the lip roll, 36 c a unit),
// its ear trimming the rest; the reeds' own ear reaches it. The brass section's lean to equal
// temperament (x0.5) scales both. Each note's tuning is written back to the band (keyCents), heard
// in the order that keeps the winds from chasing each other, the winds' mean healing to equal
// temperament as far as they sound alone (src/band.h). PJ_WIND_EAR=0: as before; PJ_WIND_EAR_LIM:
// the limit (c); PJ_WIND_EAR_LOG=1: each note's pull on stderr, 2: every change of its tuning.
//
// The room (room.h): the instruments sit in it, sound into it and hear it in
// their bores, the silent ones too. Without a room the silent flutes are not
// computed.
#pragma once

#include <functional>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include "bodycourse.h"
#include "calibrate.h"
#include "compass.h"
#include "hitvoicing.h"
#include "rng.h"
#include "room.h"
#include "voice.h"

namespace pajupilli {

struct ChoirState;  // (the choir's dealing: src/choir.cc)
struct BrassState;  // (the brass section's: src/brasssect.cc)
struct BrassHint;
class SoundingSet;

class Ensemble {
 public:
  struct BowedSeats { int players = 0, maxDiv = 1, prefer = 1; bool fixedMix = false; float gain = 1; double gap = 0.8; };  // (bowedNext)
  struct Member {
    const Instrument* inst;
    const Calibration* cal;
    double x = 1e9;  // its place across the stage (m; 1e9: by its range, high on the left)
  };
  Ensemble(const std::vector<Member>& members, bool verbose, const RoomSpec* room = nullptr);
  // maxFlutes of one instrument.
  // players: so many seats on the stage for them (0: one each); a line's spare voices sit in its player's.
  Ensemble(const Instrument& inst, const Calibration& cal, int maxFlutes, bool verbose,
           const RoomSpec* room = nullptr, int players = 0);
  void noteOn(int midi, int velocity);
  // The next note's body velocity (a held part's, Direction::bodyVel): its attack at the key's velocity, its
  // gain let go to the body's within ~0.15 s (PJ_VELBODY_HOLD, PJ_VELBODY_TAU). Phrasing.md 2.0.
  void bodyNext(int velocity) { body_ = velocity; }
  // ... and its body planned over its length (src/bodycourse.h; before its bodyNext): the gain and the player follow it.
  void bodyCourseNext(const BodyCourse& c) { course_ = c; }
  // ... and a sforzando's (the conductor's, src/sforzando.h; before its bodyNext and key): the attack's gain x attack over
  // the key's velocity's own (the lift its velocity could not give), let go to the body after hold s with tau s; the
  // players' air or bow by the same times (Performer::sforzandoNext).
  void sforzandoNext(double attack, double hold, double tau) { sfzGain_ = attack, sfzHold_ = hold, sfzTau_ = tau; }
  // The file's portamento (General MIDI 2: CC 65 on from 64, CC 5 its time, CC 84 the next key's source):
  // each key slides from the last one played on the part (or from CC 84's key, once), on a player that
  // has a portamento (the synthesizers' circuits, Performer::portamento). The time is a rate, as the Sound
  // Canvas's is (a longer interval takes longer): CC 5 0 no slide, 1 .. 127 PJ_PORTA_FAST 0.02 ..
  // PJ_PORTA_SLOW 6 s an octave, exponentially (20: 49 ms, 64: 0.36 s). PJ_PORTAMENTO=0: unread, as
  // before 2026-12-05.
  void setPortamento(int cc, int v);
  // (the orchestra hit, before a note-on) The keys that will be down as this one lands, the time since the last of the keys
  // before it is let go by then (s; 0: they overlap), and until the next change (s): src/hitchord.cc.
  void chordNext(std::vector<int> keys, double gap, double secs) { chordKeys_ = std::move(keys), chordGap_ = gap, chordSecs_ = secs; }
  // (... before a note-off) The next hit comes at this very moment: what sounds waits for it, to be led on into its chord.
  void hitLinger() { lingerAt_ = now_; }
  void noteOff(int midi);
  bool countsKeys() const;
  // A player setting, for every flute.
  void all(void (Performer::*set)(double), double x) {
    // (the brass section: a bend is each player's own fall, the dynamics its swell's base)
    if (brass_ && set == &Performer::setLipRoll) { brassBend(x); return; }
    if (brass_ && set == &Performer::setDynamics) { brassSetDynamics(x); return; }
    if (rollFeed_ && set == &Performer::setLipRoll) { wheel_ = x; bandRoll(); return; }  // (src/windear.cc)
    if (strings_ && set == &Performer::setPizzicato) sectPizzicato(x);  // (a bowed section switched: its level)
    if (share_) { shareAll(set, x); return; }  // (its own players of the shared orchestra)
    for (Slot& s : f_) (s.v->player().*set)(x);
    for (Section& k : kids_) k.ens->all(set, x);
  }
  // An instrument's own knob (Performer::setKnob): true if its players took it.
  bool instrumentKnob(int k, double x) {
    bool took = false;
    for (Slot& s : f_) took |= s.v->player().setKnob(k, x);
    for (Section& c : kids_) took |= c.ens->instrumentKnob(k, x);
    return took;
  }
  // (-play) Let a released note ring out: a new note takes the voice released
  // longest ago; a wind's the one released last if within a minor third (its
  // line keeps to its player). Live keeps its own choice.
  void setKeepTails(double secs) {
    keepTails_ = secs;
    if (Ensemble* e = shareKid()) e->setKeepTails(secs);
    for (Section& k : kids_) k.ens->setKeepTails(secs);
  }  // (how long a released note is taken to ring)
  // (-play) Velocity is loudness, as a General MIDI player's: each note's
  // voice is turned up or down on its instrument's curve (velocityGainDb), as
  // the listener's gain (the room's air is not). Live keeps the physics alone.
  void setVelocityGain(bool on) {
    velGain_ = on;
    if (Ensemble* e = shareKid()) e->setVelocityGain(on);
    for (Section& k : kids_) k.ens->setVelocityGain(on && !brass_);  // (the brass section applies its own)
  }
  // (-play) The director's cue for the key that follows (Performer::direct).
  void direct(const Cue& c) {
    if (brass_) brassCue(c);
    if (share_) { shareCue(c); return; }  // (its own players of the shared orchestra)
    for (Slot& s : f_) s.v->player().direct(c);
    for (Section& k : kids_) k.ens->direct(c);
  }
  // (-play) The winds by ear (above): the band, this part's channel, its own template (a
  // BandFamily; windEar), or -1: not listening.
  static int windEar(const Instrument& in);
  void setBand(const SoundingSet* band, int self, int fam);
  bool listens() const { return band_ && earFam_ >= 0; }
  double keyCents(int key) const;  // where it has key now (c; 0: not tuned by ear)
  double keyShare(int key) const;  // ... how much of its pull is other winds' (SoundingSet::drift)
  void setHold(bool h) {
    if (strings_) { sectPedal(h ? 127 : 0); return; }
    for (Slot& s : f_) s.v->player().setHold(h);
    for (Section& k : kids_) k.ens->setHold(h);
  }
  void sustainPedal(int cc) {
    if (strings_) { sectPedal(cc); return; }
    for (Slot& s : f_) s.v->player().sustainPedal(cc);
    for (Section& k : kids_) k.ens->sustainPedal(cc);
  }
  void render(float* left, float* right, int n);  // 48 kHz, mixed, stereo
  void render(float* out, int n);                 // ... mono
  int resets() const;
  // Every voice's air cleared (Tube::resetAir), the sections' and the shared part's too: -play's
  // guard, when the part's sound blows up (src/midifile.cc, PJ_PART_CEIL). Not while it renders.
  void resetAir();
  int lines() const { return lines_; }
  // (-play: the director's reading, bassVoices) A monosynth: a key over a held one takes its voice (a slur, or the pluck again if
  // it is hard), the next note the voice played last; a chord's keys get voices of their own.
  void setMono(bool on) { mono_ = on; }
  int size() const { return int(f_.size()); }
  bool busy() const {
    for (const Slot& s : f_)
      if (s.v->player().busy()) return true;
    for (const Section& k : kids_)
      if (k.ens->busy()) return true;
    return false;
  }
  // (A synthesizer's part, its circuits on, is silent until its first key: the oscillators' bleed
  // through the closed amplifiers and the mains hum, 83 to 101 dB down, are heard from it on.
  // weaknesses.md 2.7. PJ_SYNTH_PREKEY=1: from the start, as before.)
  bool keyed_ = false;
  // A player who can go beyond the instrument's range (-reinstrument: a guitarist's harmonics).
  void setReach(int lo, int hi) { for (Slot& s : f_) { s.lo = std::min(s.lo, lo); s.hi = std::max(s.hi, hi); lo_ = std::min(lo_, s.lo); hi_ = std::max(hi_, s.hi); } }
  // Every player, a section's own too (kids_): for a word the part's plan has for each of them.
  template <class F> void eachPlayer(F&& f) {
    for (Slot& s : f_) f(s.v->player());
    for (Section& k : kids_) k.ens->eachPlayer(f);
  }
  // Every ensemble of players, a section's own too: its models can take on parts (then placeParts).
  template <class F> void eachEnsemble(F&& f) {
    f(*this);
    for (Section& k : kids_) k.ens->eachEnsemble(f);
  }
  // One instrument of several voices (a bagpipe: a key's voice and the last one's tail) moved as one body, by their sound together
  // (src/movers.h), each block between the voices' renders and the rooms: their beams fed at the output's rate (Tube::beamOn's
  // fsFeed), rest their axis below the horizontal at rest. A drum's or a cymbal's parts, at places of their own, are carried and turned
  // together with it (src/drummoves.h).
  void moveTogether(std::unique_ptr<Mover> m, double rest) { mover_ = std::move(m), bodySet_ = {}, bodyRest_ = rest; }
  const Mover* mover() const { return mover_.get(); }  // (-out_mp4; null: they do not move together)
  Performer& player(int i) { return f_[i].v->player(); }
  Tube& model(int i) { return f_[i].v->model(); }
  void placeParts();  // (the rooms take the parts a model has taken on since: Tube::spreadOn)  // (an organ's plan talks to its player)
  int lo() const { return lo_; }  // sounding range of the whole ensemble
  int hi() const { return hi_; }
  std::string describe() const;
  // (-play) The file's notes it could not play as written (src/compass.h): counted while its keys are played.
  CompassTally& compass() { return compass_; }
  const Room* mainRoom() const { return rooms_[1].get(); }  // (null: played without a room)

 private:
  struct Slot {
    std::unique_ptr<Voice> v;
    std::string label;       // "flute 2"
    int lo, hi;              // sounding range
    int easyLo, easyHi;      // comfortable range
    int rank;                // lowest note: lower instruments play lower voices
    double pref;             // cost of choosing it (the flutes lead)
    int held = 0;            // keys down on this flute
    int lastNote = -1;
    double lastOff = -1e9;   // when its last key went up (s)
    bool active = false;     // being rendered
    int tunedNote = -1;      // the note its tuning was set for
    int ageNote = -1;        // the note sounding, and since when (s): its age
    double noteAt = -1e9;
    double cents = 0;        // its offset from equal temperament
    double gl = 1, gr = 1;   // its pan (no room): gains left and right
    double vg = 1, vgTo = 1, vgTau = 0.005, vgAt = -1;  // velocity's gain: now, its goal, how fast (s), when it was set
    double vgFull = 0, vgBody = 0;  // (an attack's velocity gain let go to its body's: bodyNext; 0: none)
    double vgHold = -1, vgDecay = -1;  // (... a sforzando's own times for it, s: sforzandoNext; -1: PJ_VELBODY_HOLD, _TAU)
    BodyCourse course;       // (... the body moving over the note: bodyCourseNext; vgVel, vgPitch: its body velocity, its pitch)
    int vgVel = 0, vgPitch = 60;
    double sg = 1;           // (a shared string orchestra's player: its part's fader, x vgTo)
    int earSelf = -2;        // (... and the part it plays for, the band's channel; -2: the ensemble's)
    std::vector<float> room; // the room's pressure here, next block
    float roomMake = 1;      // (a bass + lead's gain in the room with its send: leadBassSend)
    float went[3] = {0, 0, 0};  // (where the room has it: Tube::wentTo)
    int carried = 0;         // (the body's pose its parts have: bodySeq_)
    int moved = 0;           // (its parts' pose the room has: Tube::partsMoved)
    // The band's pull (the winds by ear): the note it is for; now, where it goes, how firmly (the
    // weight); when it was last heard, the band's version then; what the section's solve last
    // took it as; the tuning last given the player (c).
    int earNote = -1;
    double band = 0, bandTo = 0, bandMix = 0, bandAt = -1, bandSolved = 0, sent = 0, shown = 0, earShare = 0;
    unsigned bandVersion = ~0u;
  };
  void init(const std::vector<Member>& members, const RoomSpec* room);
  int fold(int f, int key, int* octaves) const;  // the key in flute f's range (a pool), -1 (an ensemble)
  int reach(int key) const;
  double cost(int f, int pitch, int octaves) const;
  double crossing(int f, int pitch, int g, int q) const;
  int pickFree(int key, int* pitch) const;  // a flute with no keys down, or -1
  int nearestHeld(int key) const;
  int holding() const;  // flutes with keys down
  bool deal(int key, int velocity);  // a mixed pool: deal a chord as a whole
  void split();
  void take(int flute, int key, int pitch, int velocity);
  void release(int key);
  void retune();  // the pajupilli intonation among the sounding flutes (adaptive just)
  bool bandEar(double dt);  // the winds by ear: each held note's band pull (true: one moved >= 1 c)
  double bandHear(int slot, int note, double* weight, double* earShare) const;
  // ... retune's right-hand side: the young's mean (weight kMean, 0: none) and the top note
  // (topPull) pulled to their band pulls.
  void bandRhs(int n, const int* idx, const bool* young, int ny, double kMean, int top, double topPull, double* b) const;
  void bandRoll();          // ... a lone brass player's lips set for it (the pitch wheel's roll and more)
  void bandSend();          // ... the section's solve about it, to the players
  void block(float* left, float* right, int n);

  static constexpr double kChord = 0.035, kSplit = 0.10, kForget = 2.0, kIdle = 1.0;
  static constexpr double kFresh = 0.25;  // silent this long after a release: a fresh start
  std::vector<Slot> f_;
  // The orchestra hit (src/orchhit.cc): no voices of its own, but sections (each an ensemble of
  // one instrument's players) that every key is scored for.
  struct Section {
    std::unique_ptr<Ensemble> ens;
    std::vector<int> offs;  // its notes: semitones from the key
    int lo, hi;             // ... folded by octaves into this range
    float gain;
    bool stops;             // its players stop with the eighth (not the piano, the drum)
    bool strings = false;   // the string section, four instruments in one block
    bool run = false, roll = false;  // a grace run up to its note; a rolled chord
    double lead = 0;        // its players act this long after a key (noteLead, and their own speaking time)
    int fixedKey = -1;      // (a drum: always this key, whatever the hit's)
  };
  struct HitEvent {
    double t;
    int section, pitch, vel;
    bool on;
    bool turn = false;  // the decoration after the landing (hitTurn)
    bool last = false;  // ... its last note, the chord's own again
    int from = -1;      // slurred from this pitch (-1: struck)
    bool force = false; // let go whoever holds it (src/hitchord.cc's own bookkeeping)
  };
  struct Hit {
    int key;
    double tuttiAt;         // when the chord lands
    double runEnd = 0;      // when the runs' last notes do
    double offAt = -1;      // the key let go early: when the hit ends
    bool stopped = false;   // the eighth is over
    int vel = 0;
    double apart = 1e9;     // since the hit before it (s)
    bool chord = false;     // a chord's keys, one orchestra (src/hitchord.cc)
    std::vector<int> keys;  // ... those still down
    bool linger = false;    // its keys are up, but the next hit is here: hitLinger
    bool turned = false;    // its decoration was dealt with: planned, or not to be
    std::vector<HitEvent> ev;  // by time
    size_t next = 0;        // the first not yet played
    std::vector<std::pair<int, int>> shares;  // section, pitch: sounding by another hit's stroke, held by this one too
    std::vector<std::pair<int, int>> holding; // (section, pitch) pairs counted in hitTrack_->held
  };
  struct HitTracker {
    static constexpr int kMaxSec = 16;
    uint16_t held[kMaxSec][128] = {};
    uint16_t shared[kMaxSec][128] = {};
    double lastRun[kMaxSec][128] = {};
  };
  void hitLetGo(const Hit& h, int section, int pitch);
  void initOrchestra(const RoomSpec* room);
  void hitOn(int key, int velocity);
  void hitTurn(Hit& h);
  // The hit's chords (src/hitchord.cc).
  bool chordOn(int key, int velocity);
  void hitSolo(Hit& h, const HitChord& c, double start, double until);
  int hitKid(const char* inst, int nth) const;  // the section of that instrument (-1: none)
  void chordTune(const double* cents);
  std::vector<int> chordKeys_;
  double chordGap_ = 0, chordSecs_ = 0, chordAt_ = -1e9, centsAt_ = -1;
  HitChord chordWas_;
  int chordSeats_[kHitSeats] = {};
  int solos_ = 0;
  double lingerAt_ = -1;
  void hitLingerEnd();
  bool chordTuned_ = false;
  double chordCents_[12] = {};
  double lastHitAt_ = -1e9;
  bool asBuilt_ = false;   // (the orchestra hit's gran cassa: at the hit's balance, not the drum kit's gain)
  int slurFrom_ = -1;      // (... from this key: that player's; -1: the nearest)
  bool slurNext_ = false;  // (the next key is slurred from the nearest held one, though a player is free)
  void hitOff(int key, bool all, bool force);
  static bool hitFolds();
  int hitKey(int key) const;  // (a key outside the compass: by octaves into it, src/orchhit.cc)
  void hitRender(float* left, float* right, int n);
  bool quiet_ = false;  // (a section of the hit: says nothing of its tuning or who plays)
  // The string ensembles (src/stringsect.cc): one ensemble of 24 players (kids_[0]), each
  // player's key dealt by the section.
  struct SectPlayer {
    int slot, sec;
    int cur, want;   // the key it plays; the key it is to play (-1: none)
    double at;       // ... from when
    int vel;
    bool late;       // (a double bass: held back by the others' pizzicato wait)
    double habit;    // its seat's own lateness (s)
    int body = 0;    // (its key's body velocity: bodyNext; 0: as vel)
    bool again = false;  // (the key it still plays struck anew: let go and begun again)
  };
  void initStrings(const Instrument& inst, const RoomSpec* room);
  void initBowed(const Instrument& inst, const Calibration& cal, const RoomSpec* room, const BowedSeats& b);
  static BowedSeats& bowedPending();
  bool own_ = false;  // (initBowed: one section of the part's own instrument)
  BowedSeats ownSeats_;
  const char* ownInst_ = nullptr;
  void drive(int slot, int pitch, int velocity, bool on, int body = 0, const BodyCourse* course = nullptr);
  void sectAssign();
  void sectOn(int key, int velocity);
  void sectOff(int key);
  // The sustain pedal for a string section (the author, 2026-11-28: "strings should take into account the sustain
  // pedal for -reinstrument grand-piano=strings"): a key let go with the pedal down is played on. The section deals
  // its keys among the players itself, so the pedal is kept here, not in each bow.
  // By the pedal's depth, always (the author: "why bother not including half pedaling always, it is a value between
  // 0..127"): a piano's half pedal lets the dampers brush the strings and the notes die sooner, so a key is played
  // on for a time that grows with the depth, 0.15 s x e^(4.6 x depth) (a quarter down 0.5 s, half 1.5 s, three
  // quarters 4.7 s), until the pedal comes up from 0.9 of the way down on, and not at all under a tenth. The pedal
  // moved while keys are held by it: their times follow.
  // A piano's pedalled notes die away and a bow's do not, so of the keys held by the pedal alone only the last
  // PJ_STRINGS_PEDAL_KEYS (6) are kept, the oldest let go. PJ_STRINGS_PEDAL=0: the pedal ignored, as it was.
  void sectPedal(int cc);
  void sectLetGo(int key);
  void sectPedalStep(int n);
  double sectDepth_ = 0, sectClock_ = 0;
  struct LateKey { int key; double up; };
  std::vector<LateKey> sectLate_;  // the keys up under the pedal, oldest first
  void sectRender(float* left, float* right, int n);
  // A bowed section switched to pizzicato (CC 80) at the pizzicato section's level, or back to its own
  // (PJ_STRINGS_PIZZ_DB, PJ_STRINGS_TREM_DB); its output's gain moving there over ~10 ms (sectGNow_; -1: never moved).
  void sectPizzicato(double x);
  bool pizzSwitched_ = false;
  float sectGNow_ = -1;
  bool strings_ = false, slow_ = false, tremolo_ = false, pizzOnly_ = false;
  std::vector<SectPlayer> sp_;
  // One string orchestra for every string part of a played file (src/stringsect.cc, the shared
  // orchestra; PJ_STRINGS_SHARED): the parts are its clients, each with its keys, its way of
  // playing (bowed, slow, tremolo, plucked) and its fader; the first of them renders it.
  struct StringShare;
  struct StringClient;
  std::shared_ptr<StringShare> share_;
  std::shared_ptr<StringClient> client_;
  int clientIdx_ = -1;
  Ensemble* shareKid() const;
  void stringsBand(const SoundingSet* band, int self, int fam);
  static std::weak_ptr<StringShare>& theShare();
  static void stringWay(Performer& p, const Instrument& in, const StringClient& c);
  void shareAll(void (Performer::*set)(double), double x);
  void shareCue(const Cue& c);
  void shareAssign();
  const Slot* stringSeat(int key) const;
  void shareRender(float* left, float* right, int n);
 public:
  // (-play) A part of the shared string orchestra: its fader is each of its players' own level
  // (setShareGain, every block before the render), not the part's output's.
  bool sharedStrings() const { return share_ != nullptr; }
  Ensemble* stringOrchestra() const { return shareKid(); }  // (-out_mp4: the players the parts share; null: its own)
  void setShareGain(float g);
  static bool shareStrings(bool on);  // (-play: the string parts built from here on share one orchestra; returns what it was)
  // (-play: the director's reading of a solo bowed part, src/director.h bowedVoices) The next
  // Ensemble built for a bowed instrument (violin, viola, cello, contrabass, fiddle) is so many of its
  // players (each its own build and habits, seated side by side `gap` m apart), dividing the held
  // keys as a section does (src/stringsect.cc: at most maxDiv keys, the extra ones given up from the
  // other end than `prefer`'s, the players kept on their lines), their sum at each player's own level
  // (fixedMix: a few desks, each line as loud as the one instrument's note) or evened to one
  // player's, x gain (a section). Taken once; players 0: as before.
  static void bowedNext(const BowedSeats& b);
  // Every voice and every seat of a render its own number, the instance of its random streams
  // (src/rng.h): the first ensemble's from 0 as before, each after it its own. (Two parts of one
  // instrument, or two sections, would otherwise play on one set of streams.) n numbers taken:
  // the first of them.
  static unsigned takeVoices(unsigned n);
  static unsigned takeSeats(unsigned n);
 private:
  // The choir (src/choir.cc, src/choir.h): one ensemble of singers (kids_[0]), each singer's key
  // dealt by its voice part.
  // (role: one voice part only (kChoirBass .. kChoirSoprano; -1: the whole choir), its singers a
  // block of the stage's width, the index-th of count from the left)
  void initChoir(const Instrument& inst, const RoomSpec* room, int role = -1, int index = 0, int count = 1);
  const Instrument* choirInst_ = nullptr;
  // The interval practice's level trims (src/intervaltrim.h) for the sections, which play keys, not voices: the key
  // before, when the last key went up, the keys held. sectionTrimDb: the new key's trim (dB), where a section's level
  // is set (the brass section's seat gain, the choir's sung velocity); sectionTrim: the velocity it is asked at (the
  // string sections, whose players' velocity is their level).
  const Instrument* ivInst_ = nullptr;
  int ivLast_ = -1;
  double ivOff_ = -1e9;
  bool ivHeld_[128] = {};
  double sectionTrimDb(int key);
  int sectionTrim(int key, int velocity);
  void sectionTrimOff(int key);
  // (the choir's room kept by value: setChoirRole builds the choir again after -play's parts are made, when the
  // part's own seated RoomSpec is gone. Until 2026-12-18 a pointer to it: freed stack read at the rebuild.)
  RoomSpec choirRoomSpec_{};
  bool choirHasRoom_ = false;
  void choirAssign();
  void choirTune();  // (the chord tuned by the spectra: src/choir.cc)
  // (a file's choir parts as one choir: src/choir.cc joinChoir)
  Ensemble* choirHost_ = nullptr;
  int choirClient_ = 0;
  int choirNumber_ = -1;  // (its dealing's stream: initChoir)
  void choirBand(int self);  // (its channel told to the choir it sings in)
  void choirKey(int who, int key, int velocity, int acc = 0, const BodyCourse* course = nullptr, double ivDb = 0);
  void choirFader(float g);
 public:
  bool wholeChoir() const;
  bool choirSings() const;  // a choir with its own singers here (projectChoir)
  void joinChoir(Ensemble& host);
  // The women of the choir (the altos, mezzos and sopranos) turned into the room by the phrases, each on her own
  // (Performer::projectOn; the owner, 2026-12-06: "females of the choir turn with their phrases even if it is a
  // choir"): their highs beamed as a voice's. part: the file's part (its draws); how many turn.
  int projectChoir(uint32_t part);
  // A part whose players are another ensemble's too (the shared string orchestra, the shared
  // choir): its fader is its players' own level (setShareGain), its output mixed as it is.
  bool sharedPart() const;
  // A sound made elsewhere, heard from one player's place in the room instead of that player (the
  // lead singer, who reads the part ahead: src/jazzsinger.h). f gives the next n samples (mono,
  // 48 kHz), in order. setFeed: a slot of this ensemble; setLeadFeed: a choir's middle seat.
  // (near: a microphone close to that place, blended in: its direct and early sound x this at the
  // listener, the reverberation it raises in the room as it was)
  // (slot2: a second place sharing the sound half and half with the first: between two seats, where no seat is. share:
  // the sound's level, with a slot2 a half)
  // The other parts' sound at this part's pianos (Pa, src/midifile.cc): the next render's n samples, added to the room's
  // pressure each piano hears (PianoModel: on its board). wantsOutside: it has a piano to push.
  void addOutside(const float* p, int n) { outside_.assign(p, p + n); outPos_ = 0; }
  bool wantsOutside() const;
  void setFeed(int slot, std::function<void(float*, int)> f, float near = 1, int slot2 = -1, float share = 1) {
    feedSlot_ = slot; feed_ = std::move(f); feedNear_ = near; feedSlot2_ = slot2; feedShare_ = slot2 >= 0 ? 0.5f : share;
  }
  // (at: where on the stage, -1 .. 1 of its half width from the middle: a duet's two a little apart)
  // pose: where the singer faces after the samples last given (down, side, radians: Tube::setRingPose); false: as it was.
  void setLeadFeed(std::function<void(float*, int)> f, double at = 0, float near = 1, std::function<bool(double*, double*)> pose = {},
                   std::function<const float*()> chest = {});
  std::function<bool(double*, double*)> feedPose_;
  // (the singer's chest apart, for the n samples feed_ last gave, already in them; null: none: JazzSinger::chestBlock)
  std::function<const float*()> feedChest_;
  std::vector<float> chestBuf_;
  int feedSlot_ = -1;
  std::vector<float> ringBuf_;  // (the fed singer's sound for its ring's parts: Tube::ringOn)
  float feedNear_ = 1;
  int feedSlot2_ = -1;
  float feedShare_ = 1;
  std::function<void(float*, int)> feed_;
 private:
  void choirOn(int key, int velocity);
  void choirOff(int key);
  void choirRender(float* left, float* right, int n);
  // The choir by ear (windEar's kBandChoir, PJ_CHOIR_EAR, on): each sung note's band pull, heard as
  // the winds hear theirs (true: one moved >= 1 c, choirTune to solve again); and where it has a key.
  bool choirEar(double dt);
 public:
  // (-play) A choir channel singing one line of a part-song: only that voice part sings it, its
  // section standing in its own block, the index-th of count across the stage from the left
  // (src/choir.cc; the director's reading, src/midifile.cc).
  void setChoirRole(int part, int index, int count);
  void setChoirStyle(int style);  // ChoirStyle (src/choir.h), of every choir of the render
 private:
  double choirKey(int key, bool share) const;
  std::shared_ptr<ChoirState> choir_;
  // The brass section (src/brasssect.cc, src/brasssect.h): one ensemble of players (kids_[0]), the
  // held keys voiced and dealt to its seats.
 public:
  void setBrassMode(int mode);           // (-play: the section the part stands for, before it plays)
  void brassHint(const BrassHint& h);    // (-play: what the song says about the next key)
  void brassExpression(double x);        // (-play: CC 11, 0..1)
 private:
  void initBrass(const Instrument& inst, const RoomSpec* room);
  void brassBuild(int mode);
  void brassCue(const Cue& c);
  void brassBend(double x);
  void brassSetDynamics(double d);
  void brassOn(int key, int velocity);
  void brassOff(int key);
  void brassAssign();
  void brassRender(float* left, float* right, int n);
  std::shared_ptr<BrassState> brass_;
  bool mixFixed_ = false;  // (a section's players: their sum not evened to one player's level)
  bool spectral_ = false;  // (the brass section: the pairs pulled by their partials, as the organ's keys)
  double jiScale_ = 1;     // (the pajupilli intonation's share: the brass section's players lean to equal temperament)
  int sheld_[128] = {};  // the held keys' velocities (0: up)
  int sacc_[128] = {};   // (... their accents over their bodies: bodyNext; 0: none)
  Rng srng_{streamSeed(Stream::kEnsembleSpread)};
  std::vector<Section> kids_;
  std::unique_ptr<Mover> mover_;  // (moveTogether)
  LapPose bodySet_;
  double bodyRest_ = 0;
  int bodySeq_ = 0;  // (how often it has gone on: Slot::carried)
  std::vector<float> carryPlace_, carryLobe_;
  void carryParts(int slot);  // (a voice's parts' places and lobes as the body has them now, into the two)
  std::vector<std::unique_ptr<Calibration>> kidCals_;
  std::vector<Hit> hits_;
  std::unique_ptr<HitTracker> hitTrack_;
  std::vector<float> hitL_, hitR_;
  bool mixed_ = false;
  bool mono_ = false;
  int seats_ = 0;  // (players on the stage; 0: one seat each voice)
  double keepTails_ = 0;
  bool velGain_ = false;
  bool panned_ = false;  // a stereo mix by each voice's pan (no room)
  double healAt_ = 0;    // when the tuning last healed (s)
  int lo_ = 127, hi_ = 0;
  CompassTally compass_;
  // (-reinstrument) Keys up to an octave under `lowest`: struck as their octave and twelfth together, the missing note's 2nd and
  // 3rd partials, the twelfth's velocity x `fifth`.
 public:
  void setTrick(int lowest, double fifth) { trickLo_ = lowest; trickFifth_ = fifth; }
 private:
  void keyOn(int key, int velocity);
  void keyOff(int key);
  int trickLo_ = 0;
  bool portaOn_ = false;
  int portaTime_ = 0, portaLast_ = -1, portaNext_ = -1, portaSrc_ = -1;  // (CC 5; the last key sounded; CC 84's; a chord's source)
  double portaAt_ = -1e9;
  int body_ = 0, bodyNow_ = 0;  // (bodyNext: asked, and for the key being played)
  BodyCourse course_, courseNow_;  // (bodyCourseNext: likewise)
  double sfzGain_ = 0, sfzHold_ = -1, sfzTau_ = -1, sfzGainNow_ = 0, sfzHoldNow_ = -1, sfzTauNow_ = -1;  // (sforzandoNext: likewise)
  double trickFifth_ = 0.7;
  bool plain_[128] = {};    // (asked for itself)
  uint8_t by_[128] = {};    // (struck for a low key: bit 0 as its octave, 1 as its twelfth)
  int owner_[128];
  int pitch_[128];
  double pressT_[128] = {};
  // The releases waiting for their strokes (strokeHold): when each key's is due (-1: none), how many.
  double offAt_[128] = {};
  int offs_ = 0;
  std::vector<std::pair<int, double>> pizzOff_;  // (the pizzicato section's, by sectClock_)
  double pizzOn_[128] = {};
  int vel_[128] = {};
  double now_ = 0, calm_ = 0, mix_ = 1;
  int lines_ = 1;
  bool pool_ = false;  // voices of one instrument (a part), not a roster of players
  std::string playing_ = "none";  // last printed: "2 x flute, piccolo"
  bool verbose_;
  bool ji_;                 // PJ_JI (1): the pajupilli intonation (adaptive just)
  unsigned long long tuneSig_ = ~0ull;  // the sounding set last tuned for (unsigned: its hash wraps, review/pads.md 5)
  const SoundingSet* band_ = nullptr;  // (the winds by ear)
  int self_ = -1, earFam_ = -1, earLog_ = 0;
  double earLim_ = 15;
  bool bandSolve_ = false;  // (a solve for the band's pull alone: not printed)
  int presses_[128] = {};    // (a blown part's key held by how many of the file's notes: struck again before its off)
  double pressedAt_[128] = {};  // (... and when it was struck last)
  bool rollFeed_ = false;   // (brass by ear, not the section's seats: the lips set for the pull)
  double wheel_ = 0;        // (... over the pitch wheel's roll)
  std::vector<std::vector<float>> buf_;
  // Three reverb channels, each a room of its own: small (the synth
  // basses), main (the room chosen; everyone else), gated (a big live room,
  // its ambience compressed and gated: the toms and drums, a snare).
  // A source sounds into its channel's room and hears that room back.
  std::unique_ptr<Room> rooms_[3];
  std::vector<int> roomSlots_[3];
  bool room_ = false;  // in rooms at all (not dry)
  static int reverbChannel(const Instrument& in);
  std::vector<float> outside_;
  size_t outPos_ = 0;
  float roomFb_ = std::getenv("PJ_ROOMFB") ? float(std::atof(std::getenv("PJ_ROOMFB"))) : 1.0f;  // room into the bores
  std::vector<float> srcBuf_;  // physical pressures for the room
  std::vector<float> partBuf_;  // ... the sources' parts at their places (Tube::parts)
  std::vector<float> dipBuf_;  // ... and the sources' directional parts
  std::vector<float> monoOut_, lg_, gc_;
  std::vector<int> go_;
  std::vector<std::pair<int, const char*>> ins_;
  std::string who_;
  std::vector<const float*> srcPtr_, dipSrc_, sc_, dc_, pc_;
  std::vector<float*> atPtr_, ac_;
  std::vector<float> qL_, qR_; // rendered, not yet handed out
  size_t qPos_ = 0;
};

}  // namespace pajupilli
