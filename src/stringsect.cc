// The string ensembles (General MIDI 49 "String Ensemble 1" and 50 "String Ensemble 2"): a string
// orchestra's section, played, not a sample or a pad.
//
// 26 players, each one bowed instrument of its own (src/bass.h): 12 violins, 5 violas, 6 cellos,
// 3 double basses (in a Baroque piece 13: 8, 2, 2, 1; stringSections), seated across the stage, the violins on the left, the basses on the right.
// A key is its sounding note. Every section plays the held keys that lie in its register, and
// divides between them as a section does (divisi): the players of a section are shared out
// evenly over its keys, at most so many keys a section (the rest are left to the other
// sections). One key in everyone's register is a unison of the sections that reach it; a chord
// is spread over the orchestra, the basses and cellos on its low notes, the violins on top.
//   - When the keys change, as few players move as will do: a player whose key is still held
//     stays on it; one whose key went up moves to a key that needs players, slurring in its bow
//     (its instrument's own legato), or lifts its bow if nothing is held.
//   - No two players start together: each acts a moment after the key, its own moment each time
//     (about 20 ms give or take 15, the desks further back a little later; PJ_STRINGS_SPREAD x).
//   - No two are alike (Performer::vary, Tube::vary; fixed for the seat): each stops its notes a
//     few cents off, has its own vibrato (rate, depth, when it begins), its own bow speed and
//     pressure, is somewhere else in its bow (the bow changes never fall together), and plays
//     its own instrument: plates, air, losses, bridge and upper resonances a little different,
//     as recorded violins differ (17 of them: 4 to 5 dB apart per third of an octave).
//     That is the section's sound: nothing is chorused.
//   - No two sections are alike either: each has its own moment at every change of the keys and
//     its habits of vibrato, bow speed and pressure; within it every stroke begins somewhere
//     else in each player's bow, so the bow changes are staggered (BowPlayer::vary).
//
// The two ensembles differ as the sampled ones do (the Sound Canvas's "Strings" and "Slow
// Strings"), by how the players play:
//   - String Ensemble 1: together within some 40 ms, a firm start of the stroke, the bow a little
//     nearer the bridge (brighter), a short release;
//   - String Ensemble 2: the players come in one after another over 300 ms and start their
//     strokes softly (the slow attack), the bow towards the fingerboard (darker), and they leave
//     one after another over 350 ms (the long release).
//
// A short key is a short stroke, acted on at once, live as from a file (bowsShortKeys). (PJ_PIZZ_LIVE=1
// live, PJ_PIZZ_FILE=1 from a file: the violins, violas and cellos act on a key 100 ms late, their pizzicato's
// wait, a key let go within it plucked, which the section then does too; the basses held back as long.)
// The pizzicato section (GM 46) has no wait: every seat, the double basses too, plucks each key at once
// (BowPlayer::pizzKey); a bowed section switched to pizzicato (CC 80: setPizzicato) does the same.
#include <algorithm>
#include <atomic>
#include <map>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include "ensemble.h"
#include "bassinst.h"
#include "director.h"
#include "knob.h"
#include "vmath.h"

namespace pajupilli {

namespace {

// A section: its instrument, its players, the keys it takes (sounding), how many keys it divides
// into at most, and which it takes when more are held: the highest (+1), the lowest (-1), or
// those nearest its middle (0).
struct StringSection {
  const char* inst;
  int players;
  int lo, hi;
  int maxDiv;
  int prefer;
};
constexpr int kNumStringSections = 4;
const StringSection kStringSections[kNumStringSections] = {
    {"violin", 12, 55, 103, 4, +1},
    {"viola", 6, 48, 72, 3, 0},
    {"cello", 3, 36, 60, 3, -1},
    {"contrabass", 3, 28, 43, 1, -1},
};
// (PJ_STRINGS_RANGES, 1: 6 cellos reaching C5 (covering A4 melodies and giving 2 cellos per note on
// a three-note low chord), 5 violas to E5, 12 violins, and 3 contrabasses dividing up to two keys
// in octaves (to E3); OrchestraReview Cello #6. 0: the old 12/6/3/3 table capped at C4 and G2.)
const StringSection* stringSections() {
  static const StringSection kBetter[kNumStringSections] = {
      {"violin", 12, 55, 103, 4, +1},
      {"viola", 5, 48, 76, 3, 0},
      {"cello", 6, 36, 72, 3, -1},
      {"contrabass", 3, 28, 52, 2, -1},
  };
  // Baroque chamber string band (PJ_STRSECT_BAROQUE=1, OrchestraReview Cello/Bass #13: 4-4-2-2-1
  // period band instead of a 26-player Romantic symphonic mass in Baroque readings; 0: full size).
  static const StringSection kBaroque[kNumStringSections] = {
      {"violin", 8, 55, 103, 4, +1},
      {"viola", 2, 48, 76, 2, 0},
      {"cello", 2, 36, 72, 2, -1},
      {"contrabass", 1, 28, 52, 1, -1},
  };
  static const bool kOn = knob("PJ_STRINGS_RANGES", 1) > 0;
  static const bool kBaroqueOn = knob("PJ_STRSECT_BAROQUE", 1) > 0;
  if (kBaroqueOn && pieceEra() == 1) return kBaroque;
  return kOn ? kBetter : kStringSections;
}

std::atomic<bool> gShareOn{false};  // (-play: Ensemble::shareStrings)

// A pizzicato part's keys are plucked at once by every seat (BowPlayer::pizzKey): the double basses
// are not held back for the others' wait, which they do not have there. PJ_PIZZ_OLD=1: as before
// 2026-12-03 (bowed, the basses 100 ms late).
bool pizzPlucks() {
  static const bool k = knob("PJ_PIZZ_OLD", 0) <= 0;
  return k;
}

}  // namespace

// --- The shared orchestra. A played file's string parts (String Ensemble 1 and 2, Tremolo
// Strings, Pizzicato Strings, on however many channels) are one string orchestra, as a score's
// are: 26 players, not 26 a part. Each part is a client: its held keys, its way of playing, its
// fader. Every section divides between all the clients' keys in its register (each client's own
// keys chosen as a part alone chooses them); a player on a client's key plays that client's way
// (bowed, the slow ensemble's eased strokes, tremolo, plucked), at that client's level (the
// file's volume and expression: the player's own gain, into the room too), under that client's
// cues. A player moving between two keys of one client slurs in its bow; to another client's key
// it lifts and starts anew. The first client renders the orchestra; the others' outputs are
// silent. (PJ_STRINGS_SHARED=0: an orchestra a part, as before.)
struct Ensemble::StringClient {
  int held[128] = {};  // the held keys' velocities (0: up)
  int acc[128] = {};   // (... their accents over their bodies: bodyNext)
  bool slow = false, tremolo = false, pizz = false;
  float gain = 1;      // its section's level (initStrings), x
  float fader = 1;     // the file's (setShareGain)
  float comp = 1;      // sharing's: its players as loud together as the orchestra it would have alone
  int self = -1;       // its channel in the band (the tuning by ear, src/windear.cc)
  bool hasCue = false;
  Cue cue;
  std::vector<std::pair<void (Performer::*)(double), double>> sets;  // its players' settings (all())
};

struct Ensemble::StringShare {
  std::unique_ptr<Ensemble> ens;  // the players
  std::vector<std::unique_ptr<Calibration>> cals;
  struct Seat {
    int slot, sec;
    int cur = -1, want = -1;        // the key it plays; the key it is to play (-1: none)
    int curWho = -1, wantWho = -1;  // ... and whose (a client)
    int lastWho = -1;               // whose its sound still is (a tail ringing on)
    double at = 0;
    int vel = 64, body = 0;
    bool late = false, again = false;  // (again: the key it still plays struck anew)
    double habit = 0;
  };
  std::vector<Seat> seats;
  std::vector<std::shared_ptr<StringClient>> clients;
  double now = 0;
  Rng rng{streamSeed(Stream::kStringShareSpread)};  // (the shared orchestra's moments: was the literal 2026)
};

std::weak_ptr<Ensemble::StringShare>& Ensemble::theShare() {
  static std::weak_ptr<StringShare> w;
  return w;
}

bool Ensemble::shareStrings(bool on) {
  static const bool kOn = knob("PJ_STRINGS_SHARED", 1) != 0;
  return gShareOn.exchange(on && kOn, std::memory_order_acq_rel);
}

Ensemble* Ensemble::shareKid() const { return share_ ? share_->ens.get() : nullptr; }

// The players listen (the tuning by ear): a part's own orchestra hears the band but its own
// channel; a shared one's players each but the channel they play for.
void Ensemble::stringsBand(const SoundingSet* band, int self, int fam) {
  if (share_) {
    client_->self = self;
    share_->ens->setBand(band, -1, fam);
    return;
  }
  if (!kids_.empty()) kids_[0].ens->setBand(band, self, fam);
}

// The string section's player on a key (a shared orchestra's: this part's own), or none. (Until 2026-12-22 a string
// section told the band it was at its tempered pitch whatever its players' fingers did.)
const Ensemble::Slot* Ensemble::stringSeat(int key) const {
  const Ensemble* e = share_ ? share_->ens.get() : kids_.empty() ? nullptr : kids_[0].ens.get();
  if (!e) return nullptr;
  for (const Slot& s : e->f_)
    if (s.earNote == key && (!share_ || s.earSelf == self_)) return &s;
  return nullptr;
}

void Ensemble::setShareGain(float g) {
  if (client_) client_->fader = g;
  else choirFader(g);
}

void Ensemble::shareAll(void (Performer::*set)(double), double x) {
  bool found = false;
  for (auto& kv : client_->sets)
    if (kv.first == set) { kv.second = x; found = true; }
  if (!found) client_->sets.push_back({set, x});
  for (const StringShare::Seat& t : share_->seats)
    if (t.curWho == clientIdx_ || (t.cur < 0 && t.lastWho == clientIdx_)) (share_->ens->f_[t.slot].v->player().*set)(x);
}

void Ensemble::shareCue(const Cue& c) {
  client_->cue = c;
  client_->hasCue = true;
  for (const StringShare::Seat& t : share_->seats)
    if (t.curWho == clientIdx_) share_->ens->f_[t.slot].v->player().direct(c);
}

void Ensemble::initStrings(const Instrument& inst, const RoomSpec* room) {
  lo_ = inst.lo;
  hi_ = inst.hi;
  slow_ = std::strcmp(inst.name, "slow-strings") == 0;
  tremolo_ = std::strcmp(inst.name, "tremolo-strings") == 0;
  pizzOnly_ = std::strcmp(inst.name, "pizzicato-strings") == 0;
  static const double kPizzDb0 = knob("PJ_STRINGS_PIZZ_DB", -3.0), kTremDb0 = knob("PJ_STRINGS_TREM_DB", 2.5);
  if (gShareOn) {
    share_ = theShare().lock();
    if (!share_) {  // the first string part: the orchestra is built, in this part's room
      share_.reset(new StringShare);
      theShare() = share_;
      std::vector<Member> members;
      const StringSection* secs = stringSections();
      for (int sec = 0; sec < kNumStringSections; ++sec) {
        const StringSection& d = secs[sec];
        const Instrument* in = findInstrument(d.inst);
        if (!in) continue;
        share_->cals.emplace_back(new Calibration(knob("PJ_NOCAL", 0) ? Calibration() : calibrate(*in, 440, nullptr)));
        for (int i = 0; i < d.players; ++i) {
          StringShare::Seat t;
          t.slot = int(members.size());
          t.sec = sec;
          t.late = std::strcmp(d.inst, "contrabass") == 0;
          t.habit = 0.004 * (i / 2) + 0.005 * share_->rng.sym();
          share_->seats.push_back(t);
          // Section contrabasses seated centre-right behind the cellos (PJ_STRSECT_BASS_SEAT=1, OrchestraReview
          // Cello/Bass #1): seating them at x = +4.7..+5.6 m outside the +-1 m mic pair created a 1.73 m path
          // difference (lambda/2 at 99 Hz), putting 30-120 Hz in anti-phase (-0.63 correlation); +0.90..+1.80 m
          // keeps right-side imaging while restoring > +0.5 low-band correlation and mono sum. 0 restores prior.
          Member mem{in, share_->cals.back().get()};
          // Orchestral desk seating arcs (PJ_STRSECT_ARC=1, OrchestraReview Cello/Bass #5): violins
          // left (-2.8..-0.7 m), violas centre-left (-0.4..+0.6 m), cellos centre-right (+0.8..+2.0 m),
          // contrabasses behind right (+0.90..+1.80 m via PJ_STRSECT_BASS_SEAT); 0 restores prior.
          static const bool kArc = knob("PJ_STRSECT_ARC", 1) > 0;
          if (t.late && knob("PJ_STRSECT_BASS_SEAT", 1) > 0) {
            mem.x = 0.90 + 0.45 * i;
          } else if (kArc) {
            const double frac = d.players > 1 ? double(i) / (d.players - 1) : 0.5;
            if (std::strcmp(d.inst, "violin") == 0) mem.x = -2.8 + 2.1 * frac;
            else if (std::strcmp(d.inst, "viola") == 0) mem.x = -0.4 + 1.0 * frac;
            else if (std::strcmp(d.inst, "cello") == 0) mem.x = 0.8 + 1.2 * frac;
          }
          members.push_back(mem);
        }
      }
      share_->ens.reset(new Ensemble(members, false, room));
      share_->ens->quiet_ = true;
      unsigned seat = Ensemble::takeSeats(unsigned(share_->ens->f_.size()));  // (this render's: src/rng.h)
      std::map<std::string, int> sat;  // (each section's seats in turn: two to a stand, BowPlayer::stand; its board)
      std::map<std::string, std::shared_ptr<BowPlayer::TurnBoard>> boards;
      for (Slot& f : share_->ens->f_) {  // (each its own player on its own instrument)
        ++seat;
        f.v->player().vary(seat);
        f.v->model().vary(seat);
        if (auto* bp = dynamic_cast<BowPlayer*>(&f.v->player())) { bp->setDoubleStops(0); const std::string nm = f.v->player().instrument().name; auto& bd = boards[nm]; if (!bd) bd = std::make_shared<BowPlayer::TurnBoard>(); bp->stand(sat[nm]++, bd); }  // (a key each)
      }
    }
    client_.reset(new StringClient);
    client_->slow = slow_;
    client_->tremolo = tremolo_;
    client_->pizz = pizzOnly_;
    client_->gain = float(knob("PJ_STRINGS_GAIN", 2.0) * (pizzOnly_ ? fastPow(10.0, kPizzDb0 / 20) : tremolo_ ? fastPow(10.0, kTremDb0 / 20) : 1.0));
    clientIdx_ = int(share_->clients.size());
    share_->clients.push_back(client_);
    strings_ = true;
    return;
  }
  std::vector<Member> members;
  // (the seats first: the players' habits are drawn on this section's own stream. On the shared kEnsembleSpread
  // seed every section of a render drew the same habits: an orchestra's ten string sections at once, the seed
  // audit 2026-12-12)
  const StringSection* secs = stringSections();
  unsigned habitSeats = 0;
  for (int sec = 0; sec < kNumStringSections; ++sec)
    if (findInstrument(secs[sec].inst)) habitSeats += unsigned(secs[sec].players);
  const unsigned seat0 = takeSeats(habitSeats);  // (this render's: src/rng.h)
  srng_.reseed(streamSeed(Stream::kSectionHabits, seat0));
  for (int sec = 0; sec < kNumStringSections; ++sec) {
    const StringSection& d = secs[sec];
    const Instrument* in = findInstrument(d.inst);
    if (!in) continue;
    kidCals_.emplace_back(new Calibration(knob("PJ_NOCAL", 0) ? Calibration() : calibrate(*in, 440, nullptr)));
    for (int i = 0; i < d.players; ++i) {
      // (its seat: the desks further back answer a little later, 4 ms a desk, and everyone has
      // a habit of its own, up to 5 ms early or late)
      const double habit = 0.004 * (i / 2) + 0.005 * srng_.sym();
      sp_.push_back({int(members.size()), sec, -1, -1, 0.0, 64, std::strcmp(d.inst, "contrabass") == 0, habit});
      Member mem{in, kidCals_.back().get()};
      static const bool kArcStand = knob("PJ_STRSECT_ARC", 1) > 0;
      if (std::strcmp(d.inst, "contrabass") == 0 && knob("PJ_STRSECT_BASS_SEAT", 1) > 0) {
        mem.x = 0.90 + 0.45 * i;
      } else if (kArcStand) {
        const double frac = d.players > 1 ? double(i) / (d.players - 1) : 0.5;
        if (std::strcmp(d.inst, "violin") == 0) mem.x = -2.8 + 2.1 * frac;
        else if (std::strcmp(d.inst, "viola") == 0) mem.x = -0.4 + 1.0 * frac;
        else if (std::strcmp(d.inst, "cello") == 0) mem.x = 0.8 + 1.2 * frac;
      }
      members.push_back(mem);
    }
  }
  Section s;
  s.ens.reset(new Ensemble(members, false, room));
  s.ens->quiet_ = true;
  s.lo = lo_;
  s.hi = hi_;
  s.gain = float(knob("PJ_STRINGS_GAIN", 2.0));  // (against one of its players alone: measured on a chord)
  // (the pizzicato section ~3 dB under the bowed one, its players' plucks as their own instruments'
  // balance them; the tremolo's bows, at 3/4 of the speed, brought up to the bowed section's level)
  static const double kPizzDb = knob("PJ_STRINGS_PIZZ_DB", -3.0), kTremDb = knob("PJ_STRINGS_TREM_DB", 2.5);
  if (pizzOnly_) s.gain *= float(fastPow(10.0, kPizzDb / 20));
  if (tremolo_) s.gain *= float(fastPow(10.0, kTremDb / 20));
  s.stops = true;
  kids_.push_back(std::move(s));
  strings_ = true;
  // How the players play (above). (The controls' knobs and the director's cues go to every
  // player after this, as to any ensemble.)
  unsigned seat = seat0;  // (taken above)
  std::map<std::string, int> sat;  // (each section's seats in turn: two to a stand, BowPlayer::stand; its board)
  std::map<std::string, std::shared_ptr<BowPlayer::TurnBoard>> boards;
  for (Slot& f : kids_[0].ens->f_) {
    Performer& p = f.v->player();
    // (each its own player on its own instrument: Performer::vary, Tube::vary)
    ++seat;
    p.vary(seat);
    f.v->model().vary(seat);
    if (auto* bp = dynamic_cast<BowPlayer*>(&p)) { bp->setDoubleStops(0); const std::string nm = p.instrument().name; auto& bd = boards[nm]; if (!bd) bd = std::make_shared<BowPlayer::TurnBoard>(); bp->stand(sat[nm]++, bd); }  // (a key each)
    StringClient way;
    way.slow = slow_;
    way.tremolo = tremolo_;
    way.pizz = pizzOnly_;
    stringWay(p, f.v->instrument(), way);
  }
}

Ensemble::BowedSeats& Ensemble::bowedPending() {
  static BowedSeats b;
  return b;
}

void Ensemble::bowedNext(const BowedSeats& b) { bowedPending() = b; }

// A solo bowed part played by a few of its players or by its section (the director's reading,
// src/director.h bowedVoices): one section of the part's own instrument, its keys dealt as the
// orchestra's sections deal theirs (sectAssign), each player its own build and habits (vary; seat 1,
// 2, ...), the desks side by side. Each plays one key (no double stops: that is what the players
// are for).
void Ensemble::initBowed(const Instrument& inst, const Calibration& cal, const RoomSpec* room, const BowedSeats& b) {
  lo_ = inst.lo + inst.transpose;
  hi_ = inst.hi + inst.transpose;
  own_ = true;
  ownSeats_ = b;
  ownInst_ = inst.name;
  std::vector<Member> members;
  const unsigned seat0 = takeSeats(unsigned(b.players));  // (this render's: src/rng.h; the habits' own stream, above)
  srng_.reseed(streamSeed(Stream::kSectionHabits, seat0));
  for (int i = 0; i < b.players; ++i) {
    Member m{&inst, &cal};
    m.x = (i - (b.players - 1) / 2.0) * b.gap;
    members.push_back(m);
    const double habit = 0.004 * (i / 2) + 0.005 * srng_.sym();
    sp_.push_back({i, 0, -1, -1, 0.0, 64, std::strcmp(inst.name, "contrabass") == 0, habit});
  }
  Section s;
  s.ens.reset(new Ensemble(members, false, room));
  s.ens->quiet_ = true;
  s.ens->mixFixed_ = b.fixedMix;
  s.lo = lo_;
  s.hi = hi_;
  s.gain = b.gain;
  s.stops = true;
  kids_.push_back(std::move(s));
  strings_ = true;
  unsigned seat = seat0;  // (taken above)
  std::map<std::string, int> sat;  // (each section's seats in turn: two to a stand, BowPlayer::stand; its board)
  std::map<std::string, std::shared_ptr<BowPlayer::TurnBoard>> boards;
  for (Slot& f : kids_[0].ens->f_) {
    ++seat;
    f.v->player().vary(seat);
    f.v->model().vary(seat);
    if (auto* bp = dynamic_cast<BowPlayer*>(&f.v->player())) { bp->setDoubleStops(0); const std::string nm = f.v->player().instrument().name; auto& bd = boards[nm]; if (!bd) bd = std::make_shared<BowPlayer::TurnBoard>(); bp->stand(sat[nm]++, bd); }
  }
}

// One of a player's settings as a new Performer has it.
static void stringNeutral(Performer& p, void (Performer::*set)(double)) {
  static const struct { void (Performer::*set)(double); double x; } kNeutral[] = {
      {&Performer::setDynamics, 0.5}, {&Performer::setBreath, 0}, {&Performer::setLipRoll, 0}, {&Performer::setAir, 0.35},
      {&Performer::setFlutter, 0}, {&Performer::setModWheel, 0}, {&Performer::setVibrato, 0}, {&Performer::setVibratoRate, 5},
      {&Performer::setBrightness, 1}, {&Performer::setHardness, 1}, {&Performer::setRelease, 0.030}, {&Performer::setFormantSpread, 0},
      {&Performer::setMute, 0}, {&Performer::setColLegno, 0}, {&Performer::setPizzicato, 0}, {&Performer::setLevelRide, 0},
      {&Performer::setAccompaniment, 0}};
  for (const auto& n : kNeutral)
    if (n.set == set) { (p.*set)(n.x); return; }
}

// A player takes a client's way of playing (and its cue, its settings).
void Ensemble::stringWay(Performer& p, const Instrument& in, const StringClient& c) {
  const bool small = std::strcmp(in.name, "violin") == 0 || std::strcmp(in.name, "viola") == 0;
  if (c.slow) {
    p.setHardness(small ? 0.08 : 0.35);  // (the stroke eases in over ~0.2 s: BowPlayer's attack)
    p.setBrightness(0.7);
    // (the release is the players leaving one after another; a slowly lifted bow whistles)
  } else {
    // Baroque period string-section playing style (PJ_STRSECT_BAROQUE_WAY=1, OrchestraReview Cello #13):
    // lighter bow air and cleaner brightness in Baroque readings instead of Mahlerian symphonic weight.
    static const bool kBaroqueWay = knob("PJ_STRSECT_BAROQUE_WAY", 1) > 0;
    const bool bar = kBaroqueWay && pieceEra() == 1;
    p.setHardness(bar ? 1.15 : 1.3);
    p.setBrightness(bar ? 1.05 : 1.25);
    if (bar) p.setAir(0.28);
  }
  // (tremolo: each bow shaking, ~13 strokes a second on its own clock; pizzicato: every key plucked,
  // never bowed: BowPlayer::pizzKey)
  p.setFlutter(c.tremolo ? 0.8 : 0.0);
  if (auto* bp = dynamic_cast<BowPlayer*>(&p)) bp->setPizzicatoOnly(c.pizz);
  p.setPizzicato(0);  // (bowed unless the client's switch is on: its sets, below)
  if (c.hasCue) p.direct(c.cue);
  for (const auto& kv : c.sets) (p.*kv.first)(kv.second);
}

// The shared orchestra's dealing: as sectAssign below, over every client's keys.
void Ensemble::shareAssign() {
  static const double kSpreadBase = knob("PJ_STRINGS_SPREAD", 1.0);
  static const bool kBarSpread = knob("PJ_STRSECT_BAROQUE_SPREAD", 1) > 0;
  const double kSpread = kSpreadBase * (kBarSpread && pieceEra() == 1 ? 0.65 : 1.0);
  const double kLate = bowsShortKeys() ? 0.0 : knob("PJ_PIZZ_MS", 100) / 1000;  // (the others' wait: PJ_PIZZ_LIVE, PJ_PIZZ_FILE only)
  StringShare& sh = *share_;
  // (PJ_NOTE_SEEDS, as sectAssign: by the moment; 0, 0 the shared orchestra, no part's compass)
  static const bool kNoteSeeds = knob("PJ_NOTE_SEEDS", 0) > 0;
  if (kNoteSeeds) sh.rng.reseed(streamSeed(Stream::kSectNoteSpread, 0, 0, unsigned(std::lround(sh.now * 100)) & 0xffff));
  auto rnd = [&]() { return sh.rng.unit(); };  // 0 .. 1
  auto gauss = [&]() { return (rnd() + rnd() + rnd() + rnd() - 2) * 1.73; };
  const StringSection* secs = stringSections();
  const int nsec = kNumStringSections;
  struct Entry { int who, key; };
  for (int sec = 0; sec < nsec; ++sec) {
    const StringSection& d = secs[sec];
    const double secAt = 0.004 * std::min(sec, 2) + 0.008 * gauss();
    std::vector<int> who;  // this section's players
    for (int i = 0; i < int(sh.seats.size()); ++i)
      if (sh.seats[i].sec == sec) who.push_back(i);
    if (who.empty()) continue;
    // Each client's keys in the section's register, at most maxDiv of them (as a part alone).
    std::vector<std::vector<int>> mine(sh.clients.size());
    size_t longest = 0;
    for (size_t c = 0; c < sh.clients.size(); ++c) {
      std::vector<int>& keys = mine[c];
      for (int k = d.lo; k <= d.hi; ++k)
        if (sh.clients[c]->held[k] > 0) keys.push_back(k);
      const size_t most = size_t(std::min(d.maxDiv, int(who.size())));
      if (keys.size() > most) {
        if (d.prefer > 0) keys.erase(keys.begin(), keys.end() - most);
        else if (d.prefer < 0) keys.resize(most);
        else {
          const double mid = 0.5 * (d.lo + d.hi);
          std::stable_sort(keys.begin(), keys.end(), [&](int a, int b) { return std::fabs(a - mid) < std::fabs(b - mid); });
          keys.resize(most);
          std::sort(keys.begin(), keys.end());
        }
      }
      longest = std::max(longest, keys.size());
    }
    // All of them, a key of each client in turn (the section's preferred end first), no more
    // than there are players.
    std::vector<Entry> entries;
    for (size_t r = 0; r < longest && entries.size() < who.size(); ++r)
      for (size_t c = 0; c < mine.size() && entries.size() < who.size(); ++c)
        if (r < mine[c].size()) entries.push_back({int(c), d.prefer > 0 ? mine[c][mine[c].size() - 1 - r] : mine[c][r]});
    // How many players a key: shared evenly, the odd ones to the first.
    std::vector<int> want(entries.size(), entries.empty() ? 0 : int(who.size() / entries.size()));
    for (size_t r = 0; !entries.empty() && r < who.size() % entries.size(); ++r) want[r] += 1;
    std::vector<int> have(entries.size(), 0), spare;
    for (int i : who) {
      const StringShare::Seat& t = sh.seats[i];
      size_t e = 0;
      while (e < entries.size() && !(entries[e].who == t.wantWho && entries[e].key == t.want)) ++e;
      if (e == entries.size()) spare.push_back(i);  // its key is gone (or it rests)
      else if (++have[e] > want[e]) { --have[e]; spare.push_back(i); }  // one too many there
    }
    size_t next = 0;
    for (size_t e = 0; e < entries.size(); ++e)
      for (; have[e] < want[e] && next < spare.size(); ++have[e]) {
        StringShare::Seat& t = sh.seats[spare[next++]];
        const StringClient& c = *sh.clients[entries[e].who];
        const bool fresh = t.want < 0 || t.wantWho != entries[e].who;
        const bool late = t.late && !(c.pizz && pizzPlucks());
        t.want = entries[e].key;
        t.wantWho = entries[e].who;
        t.again = t.want == t.cur && t.wantWho == t.curWho;  // (let go and struck again before its bow had lifted)
        t.vel = std::clamp(c.held[t.want] + int(13 * rnd()) - 6, 1, 127);
        t.body = c.acc[t.want] != 0 ? std::clamp(t.vel - c.acc[t.want], 1, 127) : 0;
        const double enter = c.slow ? 0.30 * rnd() : std::max(0.0, 0.020 + 0.015 * gauss());
        // (PJ_STRINGS_SPREAD once, below, not its square; the Baroque share squared, as heard)
        const double move = (kSpreadBase > 0 ? kSpread / kSpreadBase : 1.0) * (c.slow ? 0.10 : 0.03);
        t.at = sh.now + std::max(0.0, kSpread * ((fresh ? enter : move * rnd()) + t.habit + secAt)) + (late ? kLate : 0);
      }
    for (; next < spare.size(); ++next) {  // nothing for it: it lifts its bow
      StringShare::Seat& t = sh.seats[spare[next]];
      if (t.want < 0) continue;
      const bool slow = t.wantWho >= 0 && sh.clients[t.wantWho]->slow;
      const bool late = t.late && !(t.wantWho >= 0 && sh.clients[t.wantWho]->pizz && pizzPlucks());
      t.want = -1;
      t.wantWho = -1;
      t.at = sh.now + kSpread * (slow ? 0.35 : 0.06) * rnd() + (late ? kLate : 0);
    }
  }
}

void Ensemble::shareRender(float* left, float* right, int n) {
  std::fill(left, left + n, 0.0f);
  std::fill(right, right + n, 0.0f);
  if (clientIdx_ != 0) return;  // (the first client plays the orchestra)
  StringShare& sh = *share_;
  Ensemble& kid = *sh.ens;
  // A client that shares a section has fewer players than the part alone would (every player
  // of each section it has keys in): the file's balance was written for that part alone, so its
  // players are turned up to make the same power together (PJ_STRINGS_SHARE_COMP, 1; at most
  // 6 dB: a part left with a quarter of its players).
  static const double kComp = knob("PJ_STRINGS_SHARE_COMP", 1.0);
  const StringSection* secs = stringSections();
  const int nsec = kNumStringSections;
  for (size_t c = 0; c < sh.clients.size(); ++c) {
    int has = 0, alone = 0;
    for (int sec = 0; sec < nsec; ++sec) {
      int mine = 0, all = 0;
      for (const StringShare::Seat& t : sh.seats) {
        all += t.sec == sec;
        mine += t.sec == sec && t.wantWho == int(c);
      }
      bool keys = false;
      for (int k = secs[sec].lo; k <= secs[sec].hi && !keys; ++k) keys = sh.clients[c]->held[k] > 0;
      has += mine;
      if (keys) alone += all;
    }
    if (has > 0 && alone > 0) sh.clients[c]->comp = float(std::pow(std::clamp(double(alone) / has, 1.0, 4.0), 0.5 * kComp));
  }
  for (int done = 0; done < n;) {
    for (StringShare::Seat& t : sh.seats) {
      Slot& f = kid.f_[t.slot];
      // (its level: the client's whose key it plays, or whose note still rings in it)
      if (t.lastWho >= 0) f.sg = sh.clients[t.lastWho]->gain * sh.clients[t.lastWho]->fader * sh.clients[t.lastWho]->comp;
      if ((t.want == t.cur && t.wantWho == t.curWho && !t.again) || sh.now < t.at) continue;
      if (t.want >= 0 && t.want == t.cur && t.wantWho == t.curWho) {  // (the same key anew: a stroke of its own)
        kid.drive(t.slot, t.cur, 0, false);
        kid.drive(t.slot, t.want, t.vel, true, t.body);
      } else if (t.want >= 0 && t.wantWho == t.curWho) {
        // To its new key before it leaves the old one: a slur in the same bow.
        kid.drive(t.slot, t.want, t.vel, true, t.body);
        if (t.cur >= 0) kid.drive(t.slot, t.cur, 0, false);
      } else {
        if (t.cur >= 0) kid.drive(t.slot, t.cur, 0, false);
        if (t.want >= 0) {  // another client's key: its way of playing, its level, a new start
          const StringClient& c = *sh.clients[t.wantWho];
          // (what the part it played for last had set, and this one has not, back to where it was: until 2026-12-22 the
          // other part's vibrato, breath, wheel and cue came along)
          Performer& pl = f.v->player();
          if (t.lastWho >= 0 && t.lastWho != t.wantWho) {
            for (const auto& kv : sh.clients[t.lastWho]->sets) stringNeutral(pl, kv.first);
            if (sh.clients[t.lastWho]->hasCue && !c.hasCue) {
              pl.direct(Cue{});
              pl.clearCue();
            }
          }
          stringWay(pl, f.v->instrument(), c);
          f.sg = c.gain * c.fader * c.comp;
          f.earSelf = c.self;
          t.lastWho = t.wantWho;
          kid.drive(t.slot, t.want, t.vel, true, t.body);
        }
      }
      t.cur = t.want;
      t.curWho = t.wantWho;
      t.again = false;
    }
    const int m = std::min(n - done, 128);
    kid.render(left + done, right + done, m);
    sh.now += m / 48000.0;
    done += m;
  }
}

// A player's key, at once (the section's own dealing: not the ensemble's, which gives a key to
// one voice).
void Ensemble::drive(int slot, int pitch, int velocity, bool on, int body, const BodyCourse* course) {
  Slot& s = f_[slot];
  if (!on) {
    s.held = std::max(0, s.held - 1);
    s.lastOff = now_;
    s.v->player().noteOff(pitch);
    return;
  }
  const bool silent = s.held == 0 && !s.v->player().busy() && now_ - s.lastOff > 1.0;
  // (A seat plucking a pizzicato part's key: the pizzicato section's own key levels, measured on its
  // plucks (src/gmkeys_data.h "pizzicato-strings"), not its instrument's bowed ones; no velocity
  // table: the pull's depth is already General MIDI's curve, BowPlayer::pizzKey.)
  static const Instrument* const kPizz = findInstrument("pizzicato-strings");
  const auto* bp = dynamic_cast<const BowPlayer*>(&s.v->player());
  const bool pizz = bp && bp->plucking() && kPizz;  // (also by the switch, CC 80: until 2026-12-20 the bowed rows on top of the pull's own curve)
  if (velGain_ && (pizz || velocityAsGain(s.v->instrument()))) {
    s.vgTo = fastPow(10.0, (pizz ? std::min(6.0, gmKeyDb(*kPizz, pitch)) : velocityGainDb(s.v->instrument(), velocity, pitch)) / 20);
    s.vgTau = s.held ? 0.06 : 0.005;
    s.vgAt = now_;
    s.vgBody = 0;
    s.course = !pizz && body > 0 && course ? *course : BodyCourse{}, s.vgVel = body, s.vgPitch = pitch;
    if (s.course.speaks) s.vgTau = 0.01;  // (a bell group's first note: its attack speaks at once, out of the last one's fall)
    if (!pizz && body > 0 && (body != velocity || s.course.on())) {  // (the accent the attack's: bodyNext; its course)
      s.vgFull = s.vgTo;
      s.vgBody = fastPow(10.0, velocityGainDb(s.v->instrument(), body, pitch) / 20);
    }
    if (silent) s.vg = s.vgTo * s.sg;
  } else if (velGain_) {
    velocity = velocityRemap(s.v->instrument(), velocity, pitch);
  }
  if (body > 0 && !pizz && course && course->on()) s.v->player().bodyCourseNext(*course);
  if (body > 0 && !pizz) s.v->player().bodyNext(body);
  ++s.held;
  s.lastNote = pitch;
  s.active = true;
  s.tunedNote = -1;
  s.ageNote = pitch;
  s.noteAt = now_;
  s.v->player().noteOn(pitch, velocity);
  if (silent) s.v->model().startFresh();
  if (silent && !velGain_) s.vg = s.vgTo * s.sg;
}

// The held keys dealt to the players (see the top).
void Ensemble::sectAssign() {
  static const double kSpread = knob("PJ_STRINGS_SPREAD", 1.0);
  // (PJ_NOTE_SEEDS: the dealing's draws by its moment (10 ms) and the part's reach, not by how many came before: one
  // note's change leaves the later entries as they were; nuotintaja, 2026-12-11)
  static const bool kNoteSeeds = knob("PJ_NOTE_SEEDS", 0) > 0;
  if (kNoteSeeds) srng_.reseed(streamSeed(Stream::kSectNoteSpread, unsigned(lo_) & 0xffff, unsigned(hi_) & 0xffff, unsigned(std::lround(now_ * 100)) & 0xffff));
  const double kLate = bowsShortKeys() ? 0.0 : knob("PJ_PIZZ_MS", 100) / 1000;  // (the others' wait: PJ_PIZZ_LIVE, PJ_PIZZ_FILE only)
  auto rnd = [&]() { return srng_.unit(); };  // 0 .. 1
  auto gauss = [&]() { return (rnd() + rnd() + rnd() + rnd() - 2) * 1.73; };  // (about a unit normal)
  // A start: 20 ms after the key give or take 15 ms (its standard deviation), anew for every
  // note, on top of the seat's own habit; the slow ensemble's players one after another instead.
  auto enter = [&]() { return slow_ ? 0.30 * rnd() : std::max(0.0, 0.020 + 0.015 * gauss()); };
  const double off = kSpread * (slow_ ? 0.35 : 0.06), move = slow_ ? 0.10 : 0.03;  // (x kSpread below)
  // (the orchestra's four sections, or the part's own one: initBowed)
  const StringSection own{ownInst_, ownSeats_.players, lo_, hi_, ownSeats_.maxDiv, ownSeats_.prefer};
  const StringSection* secs = own_ ? &own : stringSections();
  const int nsec = own_ ? 1 : kNumStringSections;
  for (int sec = 0; sec < nsec; ++sec) {
    const StringSection& d = secs[sec];
    // The section's own moment, for all its players alike and anew every time: the sections do
    // not move as one (8 ms give or take; the violas and cellos answer the violins, 4 and 8 ms).
    const double secAt = 0.004 * std::min(sec, 2) + 0.008 * gauss();
    std::vector<int> who;  // this section's players
    for (int i = 0; i < int(sp_.size()); ++i)
      if (sp_[i].sec == sec) who.push_back(i);
    if (who.empty()) continue;
    // Its keys: the held ones in its register, at most maxDiv (no more than it has players).
    std::vector<int> keys;
    for (int k = d.lo; k <= d.hi; ++k)
      if (sheld_[k] > 0) keys.push_back(k);
    const size_t most = size_t(std::min(d.maxDiv, int(who.size())));
    if (keys.size() > most) {
      if (d.prefer > 0) keys.erase(keys.begin(), keys.end() - most);
      else if (d.prefer < 0) keys.resize(most);
      else {
        const double mid = 0.5 * (d.lo + d.hi);
        std::stable_sort(keys.begin(), keys.end(), [&](int a, int b) { return std::fabs(a - mid) < std::fabs(b - mid); });
        keys.resize(most);
        std::sort(keys.begin(), keys.end());
      }
    }
    // How many players a key: shared evenly, the odd ones to the section's side (the violins'
    // top notes, the others' low ones).
    std::vector<int> want(keys.size(), keys.empty() ? 0 : int(who.size() / keys.size()));
    for (size_t r = 0; !keys.empty() && r < who.size() % keys.size(); ++r) want[d.prefer > 0 ? keys.size() - 1 - r : r] += 1;
    std::vector<int> have(keys.size(), 0), spare;
    for (int i : who) {
      const auto it = std::find(keys.begin(), keys.end(), sp_[i].want);
      if (it == keys.end()) spare.push_back(i);       // its key is gone (or it rests)
      else if (++have[it - keys.begin()] > want[it - keys.begin()]) { --have[it - keys.begin()]; spare.push_back(i); }  // one too many there
    }
    // (the part's own players keep to their lines: the lowest of those moving to the lowest key,
    // and of two from one key the first desk to the upper line, as divisi is marked)
    if (own_)
      std::stable_sort(spare.begin(), spare.end(), [&](int a, int b) { return sp_[a].want != sp_[b].want ? sp_[a].want < sp_[b].want : a > b; });
    size_t next = 0;
    for (size_t k = 0; k < keys.size(); ++k)
      for (; have[k] < want[k] && next < spare.size(); ++have[k]) {
        SectPlayer& p = sp_[spare[next++]];
        const bool fresh = p.want < 0;
        p.want = keys[k];
        p.again = p.want == p.cur;  // (let go and struck again before its bow had lifted)
        p.vel = std::clamp(sheld_[keys[k]] + int(13 * rnd()) - 6, 1, 127);
        p.body = sacc_[keys[k]] != 0 ? std::clamp(p.vel - sacc_[keys[k]], 1, 127) : 0;
        p.at = now_ + std::max(0.0, kSpread * ((fresh ? enter() : move * rnd()) + p.habit + secAt)) + (p.late && !(pizzOnly_ && pizzPlucks()) ? kLate : 0);
      }
    for (; next < spare.size(); ++next) {  // nothing for it: it lifts its bow
      SectPlayer& p = sp_[spare[next]];
      if (p.want < 0) continue;
      p.want = -1;
      p.at = now_ + off * rnd() + (p.late && !(pizzOnly_ && pizzPlucks()) ? kLate : 0);
    }
  }
}

// A key beyond the section's E1 .. G7 is played an octave (or more) in, as the other instruments'
// are, not as the edge note (PJ_STRINGS_FOLD 0: the edge note, as before 2026-12-03).
static int sectFold(int key, int lo, int hi) {
  static const bool kFold = knob("PJ_STRINGS_FOLD", 1) > 0;
  if (kFold && hi - lo >= 11) {
    while (key < lo) key += 12;
    while (key > hi) key -= 12;
  }
  return std::clamp(key, lo, hi);
}

void Ensemble::sectOn(int key, int velocity) {
  velocity = sectionTrim(key, velocity);
  const int asked = key;
  key = sectFold(key, lo_, hi_);
  if (key != asked) compassNote(key % 12 == asked % 12 ? Compass::kFolded : Compass::kClamped, asked, lo_, hi_, key);
  sectLate_.erase(std::remove_if(sectLate_.begin(), sectLate_.end(), [key](const LateKey& k) { return k.key == key; }), sectLate_.end());  // (played again: the finger's, not the pedal's)
  if (pizzOnly_) {
    pizzOn_[key] = sectClock_;
    pizzOff_.erase(std::remove_if(pizzOff_.begin(), pizzOff_.end(), [key](const auto& p) { return p.first == key; }), pizzOff_.end());
  }
  if (share_) {
    if (client_->held[key] > 0) {  // (struck again while the pedal holds it: let go first; a seat's stroke begins anew)
      client_->held[key] = 0;
      shareAssign();
    }
    client_->held[key] = std::clamp(velocity, 1, 127);
    client_->acc[key] = bodyNow_ > 0 ? velocity - bodyNow_ : 0;
    shareAssign();
    return;
  }
  if (sheld_[key] > 0) {  // (struck again while the pedal holds it, as above)
    sheld_[key] = 0;
    sectAssign();
  }
  sheld_[key] = std::clamp(velocity, 1, 127);
  sacc_[key] = bodyNow_ > 0 ? velocity - bodyNow_ : 0;
  sectAssign();
  if (own_) {  // (more keys than players: one left unplayed, said once at the end)
    bool taken = false;
    for (const SectPlayer& p : sp_) taken |= p.want == key;
    if (!taken) compassChord(false);
  }
}

void Ensemble::sectOff(int key) {
  sectionTrimOff(key);
  key = sectFold(key, lo_, hi_);
  if (sectDepth_ >= 0.1) {  // (played on by the pedal)
    static const size_t kKeep = size_t(std::max(0.0, knob("PJ_STRINGS_PEDAL_KEYS", 6)));
    sectLate_.erase(std::remove_if(sectLate_.begin(), sectLate_.end(), [key](const LateKey& k) { return k.key == key; }), sectLate_.end());
    sectLate_.push_back({key, sectClock_});
    while (sectLate_.size() > kKeep) {
      const int old = sectLate_.front().key;
      sectLate_.erase(sectLate_.begin());
      sectLetGo(old);
    }
    return;
  }
  if (pizzOnly_) {  // (every player's pluck is under way: strokeHold)
    static const double kHold = strokeHold(*findInstrument("pizzicato-strings"));
    if ((share_ ? client_->held[key] : sheld_[key]) <= 0) return;  // (up already)
    for (const auto& p : pizzOff_)
      if (p.first == key) return;  // (its end is set)
    if (sectClock_ - pizzOn_[key] < kHold) { pizzOff_.push_back({key, pizzOn_[key] + kHold}); return; }
  }
  sectLetGo(key);
}

void Ensemble::sectPedal(int cc) {
  static const bool kOn = knob("PJ_STRINGS_PEDAL", 1) > 0;
  if (!kOn || pizzOnly_) return;
  sectDepth_ = std::clamp(cc / 127.0, 0.0, 1.0);
  sectPedalStep(0);
}

// The keys the pedal holds, n samples on: those whose time at this depth is over are let go.
void Ensemble::sectPedalStep(int n) {
  sectClock_ += n / 48000.0;
  for (size_t i = 0; i < pizzOff_.size();)
    if (sectClock_ >= pizzOff_[i].second) {
      const int key = pizzOff_[i].first;
      pizzOff_.erase(pizzOff_.begin() + i);
      sectLetGo(key);
    } else ++i;
  if (sectLate_.empty()) return;
  const double keep = sectDepth_ < 0.1 ? 0.0 : sectDepth_ >= 0.9 ? 1e30 : 0.15 * std::exp(4.6 * sectDepth_);
  std::vector<int> go;
  for (size_t i = 0; i < sectLate_.size();)
    if (sectClock_ - sectLate_[i].up >= keep) { go.push_back(sectLate_[i].key); sectLate_.erase(sectLate_.begin() + i); }
    else ++i;
  for (int key : go) sectLetGo(key);
}

void Ensemble::sectLetGo(int key) {
  if (share_) {
    if (client_->held[key] == 0) return;
    client_->held[key] = 0;
    shareAssign();
    return;
  }
  if (sheld_[key] == 0) return;
  sheld_[key] = 0;
  sectAssign();
}

void Ensemble::sectPizzicato(double x) {
  const bool on = x >= 0.5;
  if (pizzOnly_ || own_ || on == pizzSwitched_) return;
  pizzSwitched_ = on;
  static const double kPizzDb = knob("PJ_STRINGS_PIZZ_DB", -3.0), kTremDb = knob("PJ_STRINGS_TREM_DB", 2.5);
  const float g = float(knob("PJ_STRINGS_GAIN", 2.0) * fastPow(10.0, (on ? kPizzDb : tremolo_ ? kTremDb : 0.0) / 20));
  if (share_) { client_->gain = g; return; }  // (each seat's level follows it smoothly: Slot::vg)
  if (sectGNow_ < 0) sectGNow_ = kids_[0].gain;
  kids_[0].gain = g;
}

void Ensemble::sectRender(float* left, float* right, int n) {
  sectPedalStep(n);
  if (share_) { shareRender(left, right, n); return; }
  Ensemble& kid = *kids_[0].ens;
  const float g = kids_[0].gain;
  const float gStep = sectGNow_ < 0 ? 0.0f : float(1 - std::exp(-1 / (0.010 * 48000)));  // (switched: 10 ms)
  hitL_.resize(n);
  hitR_.resize(n);
  for (int done = 0; done < n;) {
    for (SectPlayer& p : sp_) {
      if ((p.want == p.cur && !p.again) || now_ < p.at) continue;
      if (p.want >= 0 && p.want == p.cur) kid.drive(p.slot, p.cur, 0, false), p.cur = -1;  // (the same key anew: a stroke of its own)
      p.again = false;
      // To its new key before it leaves the old one: a slur in the same bow.
      if (p.want >= 0) kid.drive(p.slot, p.want, p.vel, true, p.body);
      if (p.cur >= 0) kid.drive(p.slot, p.cur, 0, false);
      p.cur = p.want;
    }
    const int m = std::min(n - done, 128);
    kid.render(hitL_.data(), hitR_.data(), m);
    if (gStep > 0)
      for (int i = 0; i < m; ++i) {
        sectGNow_ += gStep * (g - sectGNow_);
        left[done + i] = sectGNow_ * hitL_[i];
        right[done + i] = sectGNow_ * hitR_[i];
      }
    else
      for (int i = 0; i < m; ++i) {
        left[done + i] = g * hitL_[i];
        right[done + i] = g * hitR_[i];
      }
    now_ += m / 48000.0;
    done += m;
  }
}

}  // namespace pajupilli
