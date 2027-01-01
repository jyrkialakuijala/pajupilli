#include "drumkit.h"
#include "ensemble.h"
#include "band.h"
#include "intervaltrim.h"

#include "heard.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "bassinst.h"
#include "knob.h"
#include "lead.h"
#include "parallel.h"
#include "pianoinst.h"
#include "snaregate.h"
#include "vmath.h"
#include "maqam.h"

namespace pajupilli {

namespace {

// Interval classes (semitones mod 12): the nearest simple ratio's offset from
// equal temperament (cents) and how much it matters (simpler = more).
struct Just { double cents, weight; };
constexpr Just kJust[12] = {
    {0.0, 1.0},     // 1/1, 2/1
    {11.7, 0.1},    // 16/15
    {3.9, 0.15},    // 9/8
    {15.6, 0.4},    // 6/5
    {-13.7, 0.5},   // 5/4
    {-2.0, 0.6},    // 4/3
    {-9.8, 0.05},   // 45/32
    {2.0, 0.8},     // 3/2
    {13.7, 0.35},   // 8/5
    {-15.6, 0.45},  // 5/3
    {-31.2, 0.3},   // 7/4 (the harmonic seventh: 1.75 x the root)
    {-11.7, 0.1},   // 15/8
};
constexpr double kToTempered = 0.05;  // pull of a new note to equal temperament
constexpr double kStay = 1.0;         // pull of a sounding note to where it is
constexpr double kYoung = 0.150;      // a note this young (s) is still being placed
constexpr double kMean = 4.0;         // pull of the young notes' mean to equal temperament
const double kMaxMove_ = knob("PJ_JIMOVE", 3);  // the most a sounding note's tuning moves (c)
const double kHeal_ = knob("PJ_JIHEAL", 3);     // healing towards 0 c: time constant (s; 0: none)
constexpr double kHealEvery = 0.1;              // ... re-solved this often
constexpr double kMaxCents = 35;  // (a 7/4 above a root held at 0 c: -31.2 c)

const char* name(int midi) {
  static const char* n[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  return n[midi % 12];
}

// Where each instrument is at ease (sounding MIDI), and how readily it is
// chosen when several would do: the flutes lead.
struct Comfort { const char* name; int lo, hi; double pref; };
constexpr Comfort kComfort[] = {
    {"flute", 60, 91, 0}, {"flute-c", 60, 91, 0}, {"piccolo", 79, 103, 1},
    {"alto", 55, 79, 1}, {"bass", 48, 69, 1.5},
};
constexpr double kCross = 6;    // two voices crossing (a low instrument above a higher one)

}  // namespace

Ensemble::Ensemble(const std::vector<Member>& members, bool verbose, const RoomSpec* room)
    : verbose_(verbose), ji_(std::getenv("PJ_JI") ? std::atof(std::getenv("PJ_JI")) != 0 : true) {
  init(members, room);
}

Ensemble::Ensemble(const Instrument& inst, const Calibration& cal, int maxFlutes, bool verbose,
                   const RoomSpec* room, int players)
    : verbose_(verbose), ji_(std::getenv("PJ_JI") ? std::atof(std::getenv("PJ_JI")) != 0 : true) {
  seats_ = players;
  ivInst_ = &inst;
  pool_ = true;  // (so many voices of one instrument, not so many players: see block())
  if (std::strcmp(inst.family, "choir") == 0) {  // (the choir: its parts' singers, src/choir.cc)
    std::fill(owner_, owner_ + 128, -1);
    std::fill(pitch_, pitch_ + 128, -1);
    initChoir(inst, room);
    return;
  }
  if (std::strcmp(inst.family, "brass-section") == 0) {  // (the brass section: its seats, src/brasssect.cc)
    std::fill(owner_, owner_ + 128, -1);
    std::fill(pitch_, pitch_ + 128, -1);
    initBrass(inst, room);
    return;
  }
  if (std::strcmp(inst.family, "orchestra") == 0) {  // (the orchestra hit: sections, src/orchhit.cc)
    std::fill(owner_, owner_ + 128, -1);
    std::fill(pitch_, pitch_ + 128, -1);
    if (std::strcmp(inst.name, "strings") == 0 || std::strcmp(inst.name, "slow-strings") == 0 ||
        std::strcmp(inst.name, "tremolo-strings") == 0 || std::strcmp(inst.name, "pizzicato-strings") == 0)
      initStrings(inst, room);
    else initOrchestra(room);
    return;
  }
  // (the director's players for a solo bowed part: src/stringsect.cc initBowed)
  if (bowedPending().players > 0 && bowedBass(inst)) {
    const BowedSeats b = bowedPending();
    bowedPending() = BowedSeats();
    std::fill(owner_, owner_ + 128, -1);
    std::fill(pitch_, pitch_ + 128, -1);
    initBowed(inst, cal, room, b);
    return;
  }
  // (A plucked instrument is one voice: its player takes the keys to its strings.)
  init(std::vector<Member>(inst.oneVoice() ? 1 : std::max(1, maxFlutes), Member{&inst, &cal}), room);
}

// A drum whose highs go up and down (PJ_DRUM_UPDOWN) is heard quieter at the microphones: its loudness made up
// again, the pattern alone changed (measured at -10 dB, one drum alone in the hall with its room mics:
// total power; scaled with the depth; PJ_DRUM_UPDOWN_MAKE x it).
static float upDownMake(const Instrument& in) {
  static const double upDb = knob("PJ_DRUM_UPDOWN", -10), k = knob("PJ_DRUM_UPDOWN_MAKE", 1);
  // (the owner, 2026-11-29: "cymbal is much too silent, perhaps +8 db": the ride PJ_RIDE_DB, the crashes, the splash and
  // the china PJ_CRASH_DB, in a room, direct and reverberant alike; then "a little loud, perhaps 2 db too much": 6)
  static const double rideDb = knob("PJ_RIDE_DB", 6), crashDb = knob("PJ_CRASH_DB", 6);
  const std::string n = in.name;
  auto has = [&](const char* w) { return n.find(w) != std::string::npos; };
  const bool ride = has("ride-cymbal"), cymbal = has("cymbal") && !has("reverse");
  const float louder = float(fastPow(10.0, (ride ? rideDb : cymbal ? crashDb : 0) / 20));
  if (upDb >= 0) return louder;
  const double db = ride ? 2.8 : cymbal ? 3.1 : has("hi-hat") ? 2.1 : has("brush-snare") ? 1.0 : (has("stick-snare") || has("concert-snare")) ? 0.8 : 0.0;
  return louder * float(fastPow(10.0, k * db * (-upDb / 10) / 20));
}

// The synth basses' (the owner, 2026-11-29: "doesn't need much reverb, perhaps 7 %") and the bass + lead's place in the room (the owner, 2026-11-29: "by default lead-bass could participate more in the reverb,
// perhaps 60 % reverb and 40 % dry sound"): of the energy at the microphones the reverberant field's share,
// PJ_LEADBASS_REVERB (0.6; below 0: as the others, where the room gets the sound without its level trim). Its
// total loudness kept. Returns the send (x the room's sound, the direct alike), `make` the gain on both; 1 in a dry room.
static float leadBassSend(const Instrument& in, const Room& room, double g, float* make) {
  const double directShare = room.directShare();
  static const double leadShare = knob("PJ_LEADBASS_REVERB", 0.6), bassShare = knob("PJ_SYNTHBASS_REVERB", 0.07);
  *make = 1;
  const bool lead = std::strncmp(in.name, "lead-bass+lead", 14) == 0, bass = std::strncmp(in.name, "synth-bass", 10) == 0 || std::strcmp(in.name, "fm-bass") == 0;
  const double share = lead ? leadShare : bass ? bassShare : -1;
  // (a floating part's larger room: its distance and its room are its reverb, not this share: the owner, 2026-12-06,
  // "does saw lead have enough reverb?", the bass and lead's tail in its 5 times room as dry as with no room at all)
  if (share <= 0 || share >= 1 || directShare > 0.99) return 1;
  // (What a bass's own spectrum brings of the formula's reverberant energy, measured on a line of keys 36-48,
  // 2026-11-30, in the bass's room of the larger halls (the studio) and of the studio (the booth); to be measured again
  // when the patches change.)
  const bool booth = std::strcmp(room.spec().name, "booth") == 0;
  const double c = std::strcmp(in.name, "synth-bass-1") == 0 ? (booth ? 0.432 : 1.064) : std::strcmp(in.name, "synth-bass-2") == 0 ? (booth ? 0.461 : 0.862)
                 : std::strcmp(in.name, "synth-bass-1-clean") == 0 ? (booth ? 0.091 : 0.257) : std::strcmp(in.name, "synth-bass-2-clean") == 0 ? (booth ? 0.227 : 0.82) : 1.0;
  const double r0 = c * (1 - directShare) / (directShare * g * g), r1 = share / (1 - share);
  *make = float(std::sqrt((1 + r0) / (1 + r1)));
  if (room.spec().floating) return 1.0f;  // (its loudness kept as in the band's room, the room's own share of reverberation)
  return float(std::sqrt(r1 / r0));
}

// The cymbals' and the hi-hat's sound sent into the room more, PJ_CYM_REVERB 0.5 (0: as before; 1: their
// trim up over the grand's made up in full). They are trimmed up to be heard (the crash +27 dB, the
// hi-hat +20, the ride +11..16, the grand +12), and the room gets each sound without its trim: a
// crash's reverberation stands 15 dB under the grand's, against its direct sound.
static float cymbalSend(const Instrument& in) {
  static const double k = knob("PJ_CYM_REVERB", 0.5);
  if (k <= 0 || (!std::strstr(in.name, "cymbal") && !std::strstr(in.name, "hi-hat"))) return 1;
  static const double grand = levelTrim(*findInstrument("grand-piano"));
  return float(fastPow(std::max(1.0, levelTrim(in) / grand), k));
}

unsigned Ensemble::takeVoices(unsigned n) {
  static std::atomic<unsigned> next{0};
  return next.fetch_add(n);
}

unsigned Ensemble::takeSeats(unsigned n) {
  static std::atomic<unsigned> next{0};
  return next.fetch_add(n);
}

void Ensemble::init(const std::vector<Member>& members, const RoomSpec* room) {
  std::fill(offAt_, offAt_ + 128, -1.0);
  std::fill(owner_, owner_ + 128, -1);
  std::fill(pitch_, pitch_ + 128, -1);
  f_.resize(members.size());
  const unsigned voice0 = takeVoices(unsigned(members.size()));  // (this render's numbers: its streams' own)
  int same = 0;
  for (int i = 0; i < int(f_.size()); ++i) {
    const Instrument& in = *members[i].inst;
    Slot& s = f_[i];
    s.v.reset(new Voice(in));
    if (room) s.v->model().playedIn(room->name);
    s.v->seed(voice0 + unsigned(i));  // each flute its own breath and wander
    s.v->player().setCalibration(*members[i].cal);
    s.lo = in.lo + in.transpose;
    s.hi = in.hi + in.transpose;
    s.rank = s.lo;
    s.easyLo = s.lo;
    s.easyHi = s.hi - 5;
    s.pref = 1;
    for (const Comfort& c : kComfort)
      if (std::strcmp(c.name, in.name) == 0) { s.easyLo = c.lo; s.easyHi = c.hi; s.pref = c.pref; }
    lo_ = std::min(lo_, s.lo);
    hi_ = std::max(hi_, s.hi);
    mixed_ |= members[i].inst != members[0].inst;
    int nth = 0, of = 0;
    for (int j = 0; j < int(members.size()); ++j)
      if (members[j].inst == members[i].inst) { ++of; if (j <= i) ++nth; }
    s.label = std::string(std::strncmp(in.name, "flute", 5) == 0 ? "flute" : in.name) +
              (of > 1 ? " " + std::to_string(nth) : "");
    same += of > 1;
  }
  (void)same;
  {
    // Without a room, the synth voices each get a place in the stereo
    // field (an analog polysynth's voice pan): spread by the golden ratio,
    // so the first few voices are already far apart, within +-70 %.
    // Equal power, centre at unity (as the mono mix). PJ_PANWIDTH sets it.
    static const double width = knob("PJ_PANWIDTH", 0.7);
    int k = 0;
    for (Slot& s : f_) {
      if (!s.v->instrument().circuit() || f_.size() < 2 || seats_ == 1) continue;  // (one line: the middle)
      double u = 0.5 + 0.6180339887 * k++;
      u -= std::floor(u);
      const double p = width * (2 * u - 1), a = (p + 1) * M_PI / 4;
      s.gl = std::sqrt(2.0) * std::cos(a);
      s.gr = std::sqrt(2.0) * std::sin(a);
      panned_ = true;
    }
  }
  if (room && room->volume > 0) {
    // Seats across the stage, high instruments on the left, 1 m apart.
    const int n = int(f_.size());
    std::vector<int> order(n);
    for (int i = 0; i < n; ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return f_[a].rank > f_[b].rank; });
    std::vector<double> x(n);
    const double gap = n > 16 ? 0.45 : n > 6 ? 0.8 : 1.0;  // (a string section: 24 players in 10 m)
    for (int k = 0; k < n; ++k) x[order[k]] = (k - (n - 1) / 2.0) * gap;
    // (so many players: the voices beyond them only let their tails ring, where they sit)
    if (seats_ > 0 && seats_ < n)
      for (int i = 0; i < n; ++i) x[i] = i % seats_ - (seats_ - 1) / 2.0;
    // (a section seated as it sits: the brass section's rows, src/brasssect.cc)
    for (int i = 0; i < n; ++i)
      if (members[i].x < 1e8) x[i] = members[i].x;
    // The bowed strings face where they look: two or more of them their conductor, or the middle of their arc, a point
    // ahead of their middle (the owner, 2026-12-06: "violinists and viola players, cellos and double basses are in a semi
    // circle ot several cocentric semi circles around the director, this means that their dipole, quadrupole and
    // multipole/beaming modes point not towards the listener"); one alone the listener. The point: 0.4 of their span ahead
    // (1.5 .. 3.5 m; a quartet's ~1.6 m, an orchestra's strings 3.5 m), each turned by atan((x - middle) / ahead)
    // (PJ_STRINGS_FACE=1; 0, as before: all facing the listener).
    {
      static const bool kFace = knob("PJ_STRINGS_FACE", 0) > 0;  // (0 until heard)
      std::vector<int> bowed;
      for (int i = 0; i < n; ++i)
        if (f_[i].v->dipoleAxes() && f_[i].v->model().faces()) bowed.push_back(i);
      if (kFace && bowed.size() >= 2) {
        double lo = 1e9, hi = -1e9, mid = 0;
        for (int i : bowed) lo = std::min(lo, x[i]), hi = std::max(hi, x[i]), mid += x[i];
        mid /= double(bowed.size());
        const double ahead = std::clamp(0.4 * (hi - lo), 1.5, 3.5);
        for (int i : bowed) { f_[i].v->face(std::atan2(x[i] - mid, ahead)); if (std::getenv("PJ_FACE_LOG")) std::fprintf(stderr, "face %d x %.2f yaw %.1f deg\n", i, x[i], std::atan2(x[i] - mid, ahead) * 57.3); }
      }
    }
    // The channels' rooms: small is smaller than the main one, large larger
    // (or the same where the main one already is the smallest or largest).
    // (the basses' by degrees, the booth under a studio, the studio from the small hall up: no jump as a ballad's room grows)
    const RoomSpec &booth = *findRoom("booth"), &studio = *findRoom("studio");
    RoomSpec smallRoom = booth;
    if (const double f = std::min(1.0, std::log(std::max(1.0, room->volume / 150)) / std::log(600 / 150.0)); f >= 1) smallRoom = studio;
    else if (f > 0) {
      smallRoom.volume = booth.volume * std::pow(studio.volume / booth.volume, f);
      smallRoom.rt60 = booth.rt60 * std::pow(studio.rt60 / booth.rt60, f);
      smallRoom.listener = booth.listener * std::pow(studio.listener / booth.listener, f);
    }
    smallRoom.stageX = room->stageX;
    // (a gated drum in a band's small room: a big live room of its own, the hall's, as the gated snare was approved in,
    // 2026-11-29; the studio's 0.5 s leaves the gate next to nothing to hold up and shut. PJ_SNARE_GATE_ROOM 0: the
    // band's room, as before 2026-12-23)
    const DrumGate* const gated = drumGate(f_[0].v->instrument().name);
    static const bool kGateRoom = knob("PJ_SNARE_GATE_ROOM", 1) > 0;
    RoomSpec gateRoom = *findRoom("hall");
    gateRoom.stageX = room->stageX;
    const bool ownRoom = kGateRoom && gated && !gated->close && room->volume < gateRoom.volume;
    const RoomSpec* spec[3] = {&smallRoom, ownRoom ? &gateRoom : room, findRoom("gated")};
    for (int c = 0; c < 3; ++c) {
      std::vector<double> xc;
      roomSlots_[c].clear();
      for (int i = 0; i < n; ++i)
        if (reverbChannel(f_[i].v->instrument()) == c) {
          roomSlots_[c].push_back(i);
          xc.push_back(x[i]);
        }
      if (!xc.empty()) rooms_[c].reset(new Room(*spec[c], xc));
      if (c == 1 && rooms_[c])
        if (gated) rooms_[c]->setGate(*gated);  // (a gated drum's own room: src/snaregate.h)
      // (an instrument whose sound differs with direction: how it stands in the room)
      for (size_t k = 0; k < roomSlots_[c].size(); ++k)
        if (const float* axes = f_[roomSlots_[c][k]].v->dipoleAxes())
          rooms_[c]->setAxes(int(k), axes, f_[roomSlots_[c][k]].v->dipoleParts(), f_[roomSlots_[c][k]].v->dipoleBeam());
      // (a drum lying flat: its highs up and down; PJ_DRUM_UPDOWN dB across, 0: alike all round)
      const double upDb = knob("PJ_DRUM_UPDOWN", -10);
      if (upDb < 0)
        for (size_t k = 0; k < roomSlots_[c].size(); ++k)
          if (f_[roomSlots_[c][k]].v->model().upDown()) {
            const float up[3] = {0, 0, 1};
            rooms_[c]->setUpDown(int(k), up, std::pow(10.0, upDb / 20), 1000);
          }
    }
    // (a grand recorded: mono room microphones around it, PJ_ROOM_AMB (32, two AVX-512 vectors'
    // worth) at PJ_ROOM_AMB_NEAR .. PJ_ROOM_AMB_FAR m, under the main pair; 0: none)
    for (int c = 0; c < 3; ++c) {
      if (!rooms_[c]) continue;
      bool grand = false;
      for (int i : roomSlots_[c])
        grand |= grandPiano(f_[i].v->instrument()) && std::strcmp(f_[i].v->instrument().name, "dulcimer") != 0;
      static const int kAmb = int(knob("PJ_ROOM_AMB", 32));
      if ((grand || (c == 1 && room->ambience)) && kAmb > 0) rooms_[c]->ambienceArray(kAmb, knob("PJ_ROOM_AMB_NEAR", 5), knob("PJ_ROOM_AMB_FAR", 9), grand);
    }
    placeParts();
    room_ = true;
    for (Slot& s : f_) s.room.assign(Room::kBlock, 0.0f);
  }
}

// Which reverb channel an instrument plays into: the synth basses a small
// room (their low end stays clear); the synth toms and drums the gated
// reverb (a big live room, its ambience compressed and gated: Phil Collins);
// the rest, the acoustic drums with them (the brushed kit: in the room with
// the band, its ambience open), the main one. A jazz band's upright bass stands in the band's room, beside
// the bass drum (PJ_JAZZ_BASS_ROOM 0: in the small one), its sound sent into it 4 dB less (PJ_JAZZ_BASS_REVERB).
static bool bandBass(const Instrument& in) {
  static const bool kOn = knob("PJ_JAZZ_BASS_ROOM", 1) > 0;
  return kOn && jazzBandFile() && std::strcmp(in.name, "double-bass") == 0;
}
int Ensemble::reverbChannel(const Instrument& in) {
  if ((std::strcmp(in.family, "drum") == 0 || std::strcmp(in.family, "tom") == 0) && in.circuit()) return 2;  // gated
  if (std::strcmp(in.family, "bass") == 0) return bandBass(in) ? 1 : 0;
  return 1;
}

std::string Ensemble::describe() const {
  std::string d;
  for (const Section& k : kids_) {  // (the orchestra hit: its sections, the first one's room)
    const std::string kd = k.ens->describe();
    d += (d.empty() ? "" : ", ") + kd.substr(0, kd.find(';'));
    if (&k == &kids_.back()) d += kids_[0].ens->describe().substr(std::min(kids_[0].ens->describe().size(), kids_[0].ens->describe().find(';')));
  }
  for (const Slot& s : f_) d += (d.empty() ? "" : ", ") + s.label;
  if (!mixed_ && f_.size() > 1) d = std::to_string(f_.size()) + " x " + f_[0].label.substr(0, f_[0].label.find(' '));
  static const char* const kChannel[3] = {"small", "main", "gated"};
  for (int c = 0; c < 3; ++c) {
    if (!rooms_[c]) continue;
    char b[128];
    std::snprintf(b, sizeof b, "; %s room: %s (%.0f m3, RT60 %.1f s)", kChannel[c], rooms_[c]->spec().name,
                  rooms_[c]->spec().volume, rooms_[c]->spec().rt60);
    d += b;
  }
  return d;
}

int Ensemble::holding() const {
  int h = 0;
  for (const Slot& s : f_) h += s.held > 0;
  return h;
}

// A bagpipe's drone key (below the chanter, down to its drones): the first piper's, from the one bag;
// not a voice of its own (a voice each, with a bag each, took the part's level three ways).
static bool bagDrone(const Instrument& in, int key) {
  return key >= 0 && key <= 127 && in.droneLo >= 0 && key >= in.droneLo + in.transpose && key < in.lo + in.transpose;
}

int Ensemble::fold(int f, int key, int* octaves) const {
  const Slot& s = f_[f];
  if (octaves) *octaves = 0;
  // A drone (below the melody's range, down to the instrument's drones):
  // played where it is, its pipe tuned to it.
  const int dl = s.v->instrument().droneLo;
  if (dl >= 0 && key >= dl + s.v->instrument().transpose && key < s.lo) return key;
  // An ensemble never moves a note by an octave: only instruments that reach it.
  if (mixed_) return key >= s.lo && key <= s.hi ? key : -1;
  int p = key, o = 0;
  while (p < s.lo) { p += 12; ++o; }
  while (p > s.hi) { p -= 12; ++o; }
  if (octaves) *octaves = o;
  return p >= s.lo ? p : -1;
}

double Ensemble::cost(int f, int p, int octaves) const {
  const Slot& s = f_[f];
  if (!mixed_)  // one semitone weighs as much as 0.1 s since the flute's last key went up
    return s.lastNote < 0 ? 1e9 + f : std::abs(s.lastNote - p) + 10 * (now_ - s.lastOff);
  const double strain = std::max(0, s.easyLo - p) + std::max(0, p - s.easyHi);
  const double line = s.lastNote < 0 ? 2 : std::min(2.0, 0.2 * std::abs(s.lastNote - p) + 2 * (now_ - s.lastOff));
  return strain + s.pref + line + 24 * octaves;
}

double Ensemble::crossing(int f, int p, int g, int q) const {
  if (!mixed_) return 0;
  const int a = f_[f].rank, b = f_[g].rank;
  return (a < b && p > q) || (a > b && p < q) ? kCross : 0;
}

int Ensemble::pickFree(int key, int* pitch) const {
  // Near in pitch and recently played: a line keeps to its flute; in an
  // ensemble also the instrument the note suits, not crossing the others.
  int best = -1;
  double bestCost = 1e300;
  for (int i = 0; i < int(f_.size()); ++i) {
    if (f_[i].held) continue;
    int o;
    const int p = fold(i, key, &o);
    if (p < 0) continue;
    double c = cost(i, p, o);
    for (int g = 0; g < int(f_.size()); ++g)
      if (f_[g].held) c += crossing(i, p, g, f_[g].v->player().sounding());
    if (keepTails_ > 0 && !mixed_) {
      // (-play) Let released notes ring out: the voice released longest ago
      // (never played: the longest). A wind's line keeps to its player, the
      // voice released last, whatever the leap (PJ_WINDLEAP: the widest, semitones): one horn
      // plays the part; a leap begun on another, silent one spoke 80 ms later and over the first's end.
      const Instrument& in = f_[i].v->instrument();
      const bool wind = !in.circuit() && !in.plucked() && !in.modal();
      const double age = f_[i].lastNote < 0 ? 1e6 : now_ - f_[i].lastOff;
      static const int kWindLeap = int(knob("PJ_WINDLEAP", 127));
      c = wind && f_[i].lastNote >= 0 && std::abs(f_[i].lastNote - p) <= kWindLeap && age < keepTails_ ? -1e9 + age : -age;
    }
    if (mono_) c = f_[i].lastNote < 0 ? 1e9 + i : -f_[i].lastOff;  // (a monosynth: its own voice)
    if (c < bestCost) { bestCost = c; best = i; *pitch = p; }
  }
  return best;
}

int Ensemble::nearestHeld(int key) const {
  int best = -1, bestD = 1 << 30;
  for (int i = 0; i < int(f_.size()); ++i) {
    const Slot& s = f_[i];
    if (!s.held || (mixed_ && (key < s.lo || key > s.hi))) continue;
    const int d = std::abs(s.v->player().sounding() - key);
    if (d < bestD) { bestD = d; best = i; }
  }
  return best;
}

void Ensemble::setPortamento(int cc, int v) {
  static const bool kOn = knob("PJ_PORTAMENTO", 1) > 0;
  if (!kOn) return;
  if (cc == 65) portaOn_ = v >= 64;
  else if (cc == 5) portaTime_ = std::clamp(v, 0, 127);
  else if (cc == 84) portaNext_ = std::clamp(v, 0, 127);
  else if (cc == 121) { portaOn_ = false; portaNext_ = -1; }  // (the controllers reset)
  for (Section& k : kids_) k.ens->setPortamento(cc, v);
}

void Ensemble::take(int flute, int key, int pitch, int velocity) {
  Slot& s = f_[flute];
  owner_[key] = flute;
  pitch_[key] = pitch;
  pressT_[key] = now_;
  vel_[key] = velocity;
  // A fresh note: it fits the chord, not its old place. Even on the same
  // voice and pitch it is young again (placed from 0 c, free to move), and
  // the voice takes the solved tuning at once (the player snaps to it on the
  // attack): nothing of the old tuning is remembered.
  s.tunedNote = -1;
  s.ageNote = pitch;
  s.noteAt = now_;
  s.cents = 0;
  tuneSig_ = ~0ull;  // solve again even if the sounding set looks the same
  // Taken from silence (no key, no breath, its last note gone a while, or
  // never played): it starts as a fresh instrument would, its keys and lips
  // already at this note, nothing carried over from where it stood.
  // (A wind player's own next note is not a fresh start until a second has passed: its keys
  // and lips jumping to the note 0.26 s after the last one, the oboe's F4 and G4 spoke in the
  // octave on one attack in four; left to move as they do in a phrase, F4 on none.)
  static const double kFreshWind = knob("PJ_FRESHWIND", 1.0);
  const Instrument& tin = s.v->instrument();
  const bool windLine = !tin.circuit() && !tin.plucked() && !tin.modal() && (tin.reed() || tin.lip());
  const bool silent = s.held == 0 && !s.v->player().busy() && now_ - s.lastOff > (windLine ? kFreshWind : kFresh);
  // (The interval the note is reached by, as the player practised it (src/intervaltrim.h): slurred from the note
  // held, or detached within a phrase, the last key up under a second ago; out of silence, nothing.)
  static const double kTrimPhrase = knob("PJ_INTERVAL_TRIM_PHRASE_S", 1.0);
  const bool ivSlur = s.held > 0;
  const double ivDb = s.lastNote >= 0 && (ivSlur || now_ - s.lastOff < kTrimPhrase) ? intervalTrimDb(tin, s.lastNote, pitch, ivSlur) : 0.0;
  const double ivGain = ivDb != 0 ? fastPow(10.0, ivDb / 20) : 1.0;
  // (A one-voice instrument sounds all its keys in one voice: a gain would
  // move the notes still ringing; its stroke is chosen instead.)
  // (The key's gain by the pitch it sounds: a note under the compass is played octaves up, and the gain of the
  // file's key, under the table, was its lowest note's: the bass recorder's D3 sounded as D4 23 dB too loud.)
  if (velGain_ && velocityAsGain(s.v->instrument())) {
    s.vgTo = ivGain * fastPow(10.0, velocityGainDb(s.v->instrument(), velocity, pitch) / 20);
    s.vgTau = s.held ? 0.06 : 0.005;  // a slur moves there as the breath does; an attack at once
    s.vgAt = now_;
    s.vgBody = 0;
    s.vgHold = sfzHoldNow_, s.vgDecay = sfzTauNow_;
    s.course = courseNow_, s.vgVel = bodyNow_, s.vgPitch = pitch;
    if (s.course.speaks) s.vgTau = 0.01;  // (a bell group's first note: its attack speaks at once, out of the last one's fall)
    if (bodyNow_ > 0 && (bodyNow_ != velocity || courseNow_.on() || sfzGainNow_ > 1)) {  // (the accent the attack's: the body at its own)
      s.vgFull = s.vgTo * std::max(1.0, sfzGainNow_);  // (a sforzando's lift past the velocity's: the attack's alone)
      s.vgTo = s.vgFull;
      s.vgBody = ivGain * fastPow(10.0, velocityGainDb(s.v->instrument(), bodyNow_, pitch) / 20);
    }
    if (silent) s.vg = s.vgTo;
  } else if (velGain_ && s.v->player().voicesKeys()) {
    // (one wind for every key: the key's level is its reeds' voicing, not a change of the wind that every
    // sounding key would hear; the velocity remapped by the instrument's curve alone)
    s.v->player().voiceKey(pitch, gmKeyDb(s.v->instrument(), pitch));
    s.v->player().rawVelocity(velocity);
    velocity = velocityRemap(s.v->instrument(), velocity);
  } else if (velGain_) {
    velocity = velocityRemap(s.v->instrument(), velocity, pitch, ivDb);
  }
  // (A drum at the SoundFonts' level: its one gain, never moving (drumkit.cc).)
  if (!velocityAsGain(s.v->instrument()) && !asBuilt_)
    if (const double dg = drumGainDb(s.v->instrument().name); dg != 0) s.vg = s.vgTo = fastPow(10.0, dg / 20);
  ++s.held;
  s.lastNote = pitch;
  s.active = true;
  if (bodyNow_ > 0 && courseNow_.on()) s.v->player().bodyCourseNext(courseNow_);
  if (bodyNow_ > 0 && sfzHoldNow_ >= 0) s.v->player().sforzandoNext(sfzHoldNow_, sfzTauNow_);
  if (bodyNow_ > 0) s.v->player().bodyNext(bodyNow_);
  if (portaOn_ && portaTime_ > 0) {
    // (a chord's keys, begun within 30 ms, all slide from the key before the chord, not from each other)
    if (now_ - portaAt_ > 0.03) portaSrc_ = portaLast_;
    const int from = portaNext_ >= 0 ? portaNext_ : portaSrc_;
    static const double kFast = knob("PJ_PORTA_FAST", 0.02), kSlow = knob("PJ_PORTA_SLOW", 6.0);
    if (from >= 0 && from != pitch) s.v->player().portamento(from, kFast * std::pow(kSlow / kFast, (portaTime_ - 1) / 126.0));
  }
  portaNext_ = -1;
  portaLast_ = pitch;
  portaAt_ = now_;
  s.v->player().noteOn(pitch, velocity);
  s.v->model().hit();  // (a spread drum: this stroke's own throw into the room)
  if (silent) s.v->model().startFresh();
}

// (an instrument of parts at their own places, the vibraphone's bars, a drum's rim: each part
// its own paths; again after a model takes on parts later: those the rooms do not have yet)
void Ensemble::placeParts() {
  for (int c = 0; c < 3; ++c) {
    if (!rooms_[c]) continue;
    for (size_t k = 0; k < roomSlots_[c].size(); ++k)
      if (const int np = f_[roomSlots_[c][k]].v->parts()) {
        if (const int far = f_[roomSlots_[c][k]].v->model().goesFar()) rooms_[c]->setFar(int(k), far == 2);
        rooms_[c]->setParts(int(k), np, f_[roomSlots_[c][k]].v->partPlaces(), f_[roomSlots_[c][k]].v->partLobes());
      }
  }
}

void Ensemble::carryParts(int slot) {
  Voice& v = *f_[slot].v;
  const int np = v.parts();
  const float *pl = v.partPlaces(), *lo = v.partLobes();
  carryPlace_.assign(pl, pl + 3 * np);
  carryLobe_.clear();
  if (lo) carryLobe_.assign(lo, lo + 4 * np);
  // (tilted to a side about y, bowed about x, turned about z: the way setBellPose turns the axis towards the listener)
  const double cn = std::cos(bodySet_.neck), sn = std::sin(bodySet_.neck), cb = std::cos(bodySet_.bow), sb = std::sin(bodySet_.bow),
               ct = std::cos(bodySet_.turn), st = std::sin(bodySet_.turn);
  auto turned = [&](float* p) {
    const double x = p[0] * cn + p[2] * sn, z0 = p[2] * cn - p[0] * sn, y0 = p[1];
    const double y = y0 * cb + z0 * sb, z = z0 * cb - y0 * sb;
    p[0] = float(x * ct + y * st), p[1] = float(y * ct - x * st), p[2] = float(z);
  };
  const double at[3] = {bodySet_.side, bodySet_.ahead, bodySet_.lift};
  for (int j = 0; j < np; ++j) {
    if (mover_->place(j, np, &carryPlace_[size_t(3 * j)], lo ? &carryLobe_[size_t(4 * j)] : nullptr)) continue;
    turned(&carryPlace_[size_t(3 * j)]);
    for (int k = 0; k < 3; ++k) carryPlace_[size_t(3 * j + k)] += float(at[k]);
    if (lo) turned(&carryLobe_[size_t(4 * j)]);
  }
}

void Ensemble::release(int key) {
  const int f = owner_[key];
  Slot& s = f_[f];
  owner_[key] = -1;
  --s.held;
  s.lastOff = now_;
  // (Another key held on this voice at the same pitch, a key folded into the compass slurred to the key it was
  // folded onto: its note goes on; the player's noteOff would end it. PJ_SLUR_FOLD=0: as before.)
  static const bool kSlurFold = knob("PJ_SLUR_FOLD", 1) > 0;
  if (kSlurFold)
    for (int k = 0; k < 128; ++k)
      if (k != key && owner_[k] == f && pitch_[k] == pitch_[key]) return;
  s.v->player().noteOff(pitch_[key]);
}

// A mixed pool: the new key and the keys struck just before it (still alone on
// their instruments) are dealt together over those instruments and the free
// ones, at the least total cost (comfort, lines, no crossings with each other
// or with the voices already sounding).
bool Ensemble::deal(int key, int velocity) {
  int keys[8], nk = 0, cand[16], nc = 0;
  for (int k = 0; k < 128 && nk < 5; ++k)
    if (owner_[k] >= 0 && now_ - pressT_[k] < kChord && f_[owner_[k]].held == 1) keys[nk++] = k;
  keys[nk++] = key;
  for (int i = 0; i < int(f_.size()) && nc < 16; ++i) {
    bool movable = false;
    for (int j = 0; j + 1 < nk; ++j) movable |= owner_[keys[j]] == i;
    if (!f_[i].held || movable) cand[nc++] = i;
  }
  if (nc < nk) return false;
  int fixed[16], fixedP[16], nf = 0;
  for (int i = 0; i < int(f_.size()) && nf < 16; ++i) {
    bool isCand = false;
    for (int j = 0; j < nc; ++j) isCand |= cand[j] == i;
    if (f_[i].held && !isCand) { fixed[nf] = i; fixedP[nf++] = f_[i].v->player().sounding(); }
  }
  // Exhaustive: at most 6 keys over at most 16 instruments, pruned by cost.
  int pick[8], pickP[8], best[8], bestP[8];
  bool used[16] = {};
  double bestCost = 1e300;
  auto search = [&](auto&& self, int j, double c) -> void {
    if (c >= bestCost) return;
    if (j == nk) {
      bestCost = c;
      std::copy(pick, pick + nk, best);
      std::copy(pickP, pickP + nk, bestP);
      return;
    }
    for (int ci = 0; ci < nc; ++ci) {
      if (used[ci]) continue;
      const int f = cand[ci];
      int o;
      const int p = fold(f, keys[j], &o);
      if (p < 0) continue;
      double add = cost(f, p, o);
      for (int m = 0; m < nf; ++m) add += crossing(f, p, fixed[m], fixedP[m]);
      for (int m = 0; m < j; ++m) add += crossing(f, p, pick[m], pickP[m]);
      used[ci] = true;
      pick[j] = f;
      pickP[j] = p;
      self(self, j + 1, c + add);
      used[ci] = false;
    }
  };
  search(search, 0, 0.0);
  if (bestCost >= 1e300) return false;
  // Move the keys that are better elsewhere (struck within kChord: their
  // attack has hardly begun), then add the new one.
  bool moved = false;
  for (int j = 0; j + 1 < nk; ++j) {
    const int k = keys[j];
    if (owner_[k] == best[j] && pitch_[k] == bestP[j]) continue;
    const double t = pressT_[k];
    release(k);
    take(best[j], k, bestP[j], vel_[k]);
    pressT_[k] = t;
    moved = true;
  }
  take(best[nk - 1], key, bestP[nk - 1], velocity);
  if (verbose_ && (nk > 1 || moved)) {
    std::string d = "deal:";
    for (int j = 0; j < nk; ++j)
      d += strf(" %s%d %s%s", name(bestP[j]), bestP[j] / 12 - 1, f_[best[j]].label.c_str(), j + 1 < nk ? "," : "");
    say(stderr, "%s\n", d.c_str());
  }
  return true;
}

// A key beyond every instrument of an ensemble: into its range by octaves (the
// keyboard's folding does this already when live).
int Ensemble::reach(int key) const {
  if (!mixed_ || key < 0 || key > 127) return key;
  while (key < lo_) key += 12;
  while (key > hi_) key -= 12;
  return key;
}

// A blown part's key struck again before its note was let go (two of the file's notes on one key,
// overlapping): the first note's off left the second silent at once, a trumpet's 1 s note cut to
// 0.1 s. Its offs counted (PJ_KEY_COUNT, 1: the brass and the brass section; 0: as before): the
// key goes up with the last. (A struck or plucked one is let go at the first off, as a key is.)
// Only an off within PJ_KEY_COUNT_S (0.3 s) of the new strike is taken as the old note's: a file's
// note-on that never had its off would otherwise hold the key past every later note.
bool Ensemble::countsKeys() const {
  static const bool kOn = knob("PJ_KEY_COUNT", 1) > 0;
  return kOn && (brass_ || (!f_.empty() && f_[0].v->instrument().lip()));
}

void Ensemble::noteOn(int key, int velocity) {
  CompassScope compassScope(&compass_);
  keyed_ = true;
  bodyNow_ = trickLo_ > 0 ? 0 : body_;  // (an octave trick's keys: as played)
  courseNow_ = bodyNow_ > 0 ? course_ : BodyCourse{};
  body_ = 0, course_ = BodyCourse{};
  sfzGainNow_ = sfzGain_, sfzHoldNow_ = sfzHold_, sfzTauNow_ = sfzTau_;
  sfzGain_ = 0, sfzHold_ = sfzTau_ = -1;
  if (key >= 0 && key < 128 && countsKeys()) {
    ++presses_[key];
    pressedAt_[key] = now_;
  }
  if (trickLo_ <= 0 || key < 0 || key > 127) { keyOn(key, velocity); return; }
  if (key >= trickLo_ - 12 && key < trickLo_) {
    for (int i = 0; i < 2; ++i) {
      const int t = key + (i ? 19 : 12);
      const int v = std::clamp(int(std::lround(velocity * (i ? trickFifth_ : 1.0))), 1, 127);
      const bool now = owner_[t] >= 0 && now_ - pressT_[t] < 0.02;  // (the chord has it already)
      by_[t] |= uint8_t(1 << i);
      if (!now || vel_[t] < v) keyOn(t, v);
    }
    return;
  }
  plain_[key] = true;
  if (by_[key] && owner_[key] >= 0 && now_ - pressT_[key] < 0.02 && vel_[key] >= velocity) return;
  keyOn(key, velocity);
}

void Ensemble::noteOff(int key) {
  if (key >= 0 && key < 128 && countsKeys()) {
    static const double kWithin = knob("PJ_KEY_COUNT_S", 0.3);
    if (presses_[key] > 1 && now_ - pressedAt_[key] < kWithin) { --presses_[key]; return; }
    presses_[key] = 0;
  }
  if (trickLo_ <= 0 || key < 0 || key > 127) { keyOff(key); return; }
  if (key >= trickLo_ - 12 && key < trickLo_) {
    for (int i = 0; i < 2; ++i) {
      const int t = key + (i ? 19 : 12);
      if (!(by_[t] & (1 << i))) continue;
      by_[t] &= uint8_t(~(1 << i));
      if (!by_[t] && !plain_[t]) keyOff(t);
    }
    return;
  }
  plain_[key] = false;
  if (!by_[key]) keyOff(key);
}

void Ensemble::keyOn(int key, int velocity) {
  if (choir_) { choirOn(key, velocity); return; }
  if (brass_) { brassOn(key, velocity); return; }
  if (strings_) { sectOn(key, velocity); return; }
  if (!kids_.empty()) { hitOn(key, velocity); return; }
  if (f_.empty()) return;  // (nothing to play: an ensemble whose init took no voice, src/orchhit.cc's PJ_HIT_ONLY)
  if (bagDrone(f_[0].v->instrument(), key)) {
    f_[0].active = true;  // (computed while the drones sound: the player's busy() keeps it)
    f_[0].v->player().noteOn(key, velocity);
    return;
  }
  if (const int r = reach(key); r != key) {
    if (key >= 0 && key <= 127) compassNote(Compass::kFolded, key, lo_, hi_, r);
    key = r;
  }
  if (key < 0 || key > 127) return;
  if (offs_ > 0 && offAt_[key] >= 0) { offAt_[key] = -1; --offs_; }  // (struck again: let go for it)
  if (owner_[key] >= 0)
    if (auto* bow = dynamic_cast<BowPlayer*>(&f_[size_t(owner_[key])].v->player()); bow && bow->portatoWaits(pitch_[key])) {  // (the same bow goes on: not let go)
      bow->noteOn(pitch_[key], velocity);
      vel_[key] = velocity, pressT_[key] = now_;
      return;
    }
  if (owner_[key] >= 0) release(key);
  bool chord = false;
  for (int k = 0; k < 128; ++k)
    if (owner_[k] >= 0 && now_ - pressT_[k] < kChord) chord = true;
  const int h = holding();
  // Silence, a chord, or more lines expected than flutes holding: a flute of
  // its own; otherwise a slur on the nearest held flute.
  bool own = h == 0 || chord || h < lines_;
  // A synth (a pool of circuits) is a polysynth: every key a voice of its
  // own, so a held note is never taken over and restarted elsewhere. Only
  // the portamento gesture slurs on the held voice: a soft key, softer than
  // the last one held (Performer::articulate's glide thresholds).
  if (!own && !mixed_ && (f_[0].v->instrument().circuit() || f_[0].v->instrument().plucked())) {
    static const double glideVel = knob("PJ_GLIDEVEL", 45), dvGlide = knob("PJ_DVGLIDE", 30);
    int lastVel = 64;
    double lastT = -1e9;
    for (int k = 0; k < 128; ++k)
      if (owner_[k] >= 0 && pressT_[k] > lastT) { lastT = pressT_[k]; lastVel = vel_[k]; }
    own = !(velocity <= glideVel && velocity - lastVel <= -dvGlide);
    // The pads have no portamento: every key its own voice, always.
    if (std::strcmp(f_[0].v->instrument().family, "pad") == 0 || std::strcmp(f_[0].v->instrument().family, "fx") == 0)
      own = true;  // (nor the effects: a struck plate does not slide)
    // synth-bass-2: 303-style slide on any overlapping note (not chords).
    if (std::strcmp(f_[0].v->instrument().name, "synth-bass-2") == 0) own = false;
  }
  if (mono_ && h > 0 && !chord) own = false;
  if (slurNext_ && h > 0) own = false;
  const int slurF = slurNext_ && slurFrom_ >= 0 && slurFrom_ < 128 ? owner_[slurFrom_] : -1;
  slurNext_ = false;
  slurFrom_ = -1;
  if (mixed_) {
    if (own && deal(key, velocity)) return;
    // A slur, or no free instrument reaches the note: the nearest instrument
    // whose range has it moves to it (its old key stays held under the new one).
    int f = nearestHeld(key), p = key;
    if (f < 0) f = pickFree(key, &p);
    if (f < 0) { compassNote(Compass::kSilent, key, lo_, hi_); return; }
    if (verbose_ && own && f_[f].held)
      say(stderr, "move: %s%d to %s (from %s%d)\n", name(key), key / 12 - 1, f_[f].label.c_str(),
                   name(f_[f].v->player().sounding()), f_[f].v->player().sounding() / 12 - 1);
    take(f, key, p, velocity);
    return;
  }
  int f = -1, p = key;
  if (own) f = pickFree(key, &p);
  // (A slur onto the held voice folds the key into its compass as a free voice would: played as written, a key
  // under the trumpet's E3 slurred from one inside it was asked of the trumpet as written and was silent;
  // tools/intervals.py, 2026-12-10. PJ_SLUR_FOLD=0: as before.)
  static const bool kSlurFold = knob("PJ_SLUR_FOLD", 1) > 0;
  if (f < 0) { f = slurF >= 0 && !own ? slurF : nearestHeld(key); p = f >= 0 && kSlurFold ? fold(f, key, nullptr) : key; }
  if (f < 0) { f = 0; p = fold(0, key, nullptr); }
  if (p < 0) { compassNote(Compass::kSilent, key, f_[f].lo, f_[f].hi); return; }
  if (p != key) compassNote(Compass::kFolded, key, f_[f].lo, f_[f].hi, p);
  else compassPlain(p);
  take(f, key, p, velocity);
}

void Ensemble::keyOff(int key) {
  if (choir_) { choirOff(key); return; }
  if (brass_) { brassOff(key); return; }
  if (strings_) { sectOff(key); return; }
  if (!kids_.empty()) { hitOff(key, true, false); return; }
  if (!f_.empty() && bagDrone(f_[0].v->instrument(), key)) { f_[0].v->player().noteOff(key); return; }
  key = reach(key);
  if (key < 0 || key > 127 || owner_[key] < 0) return;
  // (the stroke is under way; let go at its very moment, the jazz guitar's ghost stroke)
  const Instrument& in = f_[owner_[key]].v->instrument();
  const double hold = strokeHold(in), since = now_ - pressT_[key];
  if (hold > 0 && since < hold && !(since < 1e-4 && std::strcmp(in.name, "jazz-guitar") == 0)) {
    if (offAt_[key] < 0) ++offs_;
    offAt_[key] = pressT_[key] + hold;
    return;
  }
  release(key);
}

// Two keys held together on one flute for longer than a slur's overlap: the
// older note is another line; give it a flute of its own.
void Ensemble::split() {
  if (mono_) return;
  for (int i = 0; i < int(f_.size()); ++i) {
    Slot& s = f_[i];
    if (s.held < 2) continue;
    const int cur = s.v->player().sounding();
    int curKey = -1;
    for (int k = 0; k < 128; ++k)
      if (owner_[k] == i && pitch_[k] == cur) curKey = k;
    if (curKey < 0 || now_ - pressT_[curKey] < kSplit) continue;
    for (int k = 0; k < 128; ++k) {
      if (owner_[k] != i || k == curKey) continue;
      int p;
      const int nf = pickFree(k, &p);
      if (nf < 0) return;
      --s.held;
      s.v->player().noteOff(pitch_[k]);  // not sounding there: only leaves its key stack
      const double t = pressT_[k];
      take(nf, k, p, vel_[k]);
      pressT_[k] = t;
      if (verbose_) say(stderr, "poly: note %d moves to %s\n", p, mixed_ ? f_[nf].label.c_str() : ("flute " + std::to_string(nf + 1)).c_str());
    }
  }
}

void Ensemble::retune() {
  if (chordTuned_) {  // (the orchestra hit's chord: every player at its ratio over the root)
    for (Slot& s : f_) {
      const int p = s.held ? s.v->player().sounding() : -1;
      if (p >= 0) s.v->player().setTuning(chordCents_[p % 12]);
    }
    return;
  }
  if (tunedToMaqam()) return;  // (the maqam is the tuning: the calibration has it)
  int idx[64], note[64], n = 0;
  unsigned long long sig = 0;
  for (int i = 0; i < int(f_.size()) && n < 64; ++i) {
    const Performer& p = f_[i].v->player();
    if (!f_[i].held || !p.busy() || p.sounding() < 0) continue;
    idx[n] = i;
    note[n] = p.sounding();
    if (f_[i].ageNote != note[n]) {  // a new note on this voice: its age starts
      f_[i].ageNote = note[n];
      f_[i].noteAt = now_;
    }
    sig = sig * 1000003u + unsigned(i * 131 + note[n] + 1);
    ++n;
  }
  // Healing: while the sounding set stays the same (and none is young), the
  // notes slowly let go of where they are: every kHealEvery each anchor is
  // what it was times exp(-dt / kHeal), and the chord is solved again. The
  // intervals still ask for their ratios, so the chord stays just while its
  // common offset heals to equal temperament (its weighted mean to 0 c); a
  // note left alone, or with no harmonic reason to be off, goes back to 0 c.
  bool heal = false;
  const bool same = sig == tuneSig_;
  if (same && !bandSolve_) {  // (bandSolve_: the winds' band pull moved, src/windear.cc)
    if (kHeal_ <= 0 || n == 0 || now_ - healAt_ < kHealEvery) return;
    for (int i = 0; i < n; ++i)
      if (now_ - f_[idx[i]].noteAt < kYoung) return;
    heal = true;
  }
  healAt_ = now_;
  tuneSig_ = sig;
  const double decay = heal ? std::exp(-kHealEvery / kHeal_) : 1.0;
  // Least squares: sum_pairs w (c_j - c_i - d_ij)^2 + sum_i l_i (c_i - a_i)^2
  // (+ the young notes' mean, below).
  // Who moves: the notes younger than kYoung are still being placed. If they
  // are fewer than the notes already sounding, those stay where they are and
  // the young fit them; if they are as many or more (a chord struck at once, a
  // rolled one, a new chord over one held note), they are placed together,
  // their mean on equal temperament, and the older minority moves to fit them.
  bool young[64];
  int ny = 0;
  for (int i = 0; i < n; ++i) ny += young[i] = now_ - f_[idx[i]].noteAt < kYoung;
  const bool oldStay = n - ny > ny;
  // A note already sounding (tuned before, past kYoung) moves at most
  // kMaxMove from where it is: solved freely, then any that would move further
  // pinned at its limit and the rest solved again around it.
  // A seventh over a sounding root, and the root's chord tones (its octaves,
  // third and fifth) tuned to it as one chord:
  //   - a minor seventh, major third (or none): the harmonic seventh, 4:5:6:7
  //     (1.75 x the root; 7/5 from the third, 7/6 from the fifth), or the
  //     5-limit 45/32 and 6/5 would pull it back up;
  //   - a minor seventh, minor third (no major one): 1.8 x the root,
  //     1 : 1.2 : 1.5 : 1.8 (a pure fifth from the third, 6/5 from the fifth;
  //     1.75 would put the third's fifth 47 c flat);
  //   - a major seventh, major third: 15/8 (1 + 7/8), 8:10:12:15, as the table;
  //   - a major seventh, minor third: 1.9 x the root, 10:12:15:19 (19/12 from
  //     the third, within 4 c of tempered; 15/8 would put it 27 c flat).
  // root7[i]: the root of note i's seventh; sev7[i]: its offset from the root (c).
  auto pcOf = [&](int a, int k) { return ((note[a] - note[k]) % 12 + 12) % 12; };
  int root7[64];
  bool minor7[64];
  double sev7[64];
  for (int i = 0; i < n; ++i) {
    root7[i] = -1;
    minor7[i] = false;
    for (int want : {10, 11})
      for (int k = 0; k < n && root7[i] < 0; ++k)
        if (pcOf(i, k) == want) root7[i] = k;
    if (root7[i] < 0) continue;
    bool m3 = false, M3 = false;
    for (int o = 0; o < n; ++o) {
      m3 |= pcOf(o, root7[i]) == 3;
      M3 |= pcOf(o, root7[i]) == 4;
    }
    minor7[i] = m3 && !M3;
    const bool major7 = pcOf(i, root7[i]) == 11;
    sev7[i] = major7 ? (minor7[i] ? 1200 * std::log2(1.9) - 1100 : kJust[11].cents)
                     : (minor7[i] ? 1200 * std::log2(1.8) - 1000 : kJust[10].cents);
  }
  // The offset of x from y (c_x - c_y) the seventh asks for, if one of them is
  // the seventh of a root the other is a chord tone of.
  auto seventh = [&](int x, int y, double* d) {
    for (int pass = 0; pass < 2; ++pass) {
      const int sv = pass ? y : x, o = pass ? x : y, k = root7[sv];
      if (k < 0) continue;
      const int pc = pcOf(o, k);
      if (pc != 0 && pc != 7 && pc != (minor7[sv] ? 3 : 4)) continue;
      const double off = sev7[sv] - kJust[pc].cents;  // c_sv - c_o
      *d = pass ? -off : off;
      return true;
    }
    return false;
  };
  // A virtual pitch: the chord heard as harmonics h_i of one low fundamental
  // F (a note's nominal frequency / N, N = 1..32); each note to its nearest
  // harmonic. Cost: the harmonics' size (log2: 4:5:6 before 8:10:12; a
  // seventh harmonic a little more, so a cluster is 8:9:10, not 7:8:9) and the
  // squared deviations (20 c units); none further than kMaxCents. Favoured, as a
  // chord heard over its root r: a fifth (or a bare minor seventh: 7/4) with
  // h_r a power of two (1 : 1.5); a
  // major triad, h_r = 4 x 2^k (1 : 1.25 : 1.5: a seventh then 14 = 1.75 x
  // the root, a major seventh 15); a minor triad, h_r = 10 x 2^k (1 : 1.2 :
  // 1.5: a seventh 18, a major seventh 19), whatever the voicing; both
  // thirds an octave apart: the higher one the overtone (below). A cluster
  // takes any N. The pairs then ask for these intervals (vpCents: each note's
  // place over F, from equal temperament); none fits: the interval table.
  static const bool kVirtual = knob("PJ_JIVIRTUAL", 1) > 0;
  double vpCents[64];
  int vpH[64], vpRoot = -1, vpN = 0;
  bool vp = false;
  if (kVirtual && n > 1) {
    double best = 1e300;
    int h[64];
    auto pc = [&](int a, int r) { return ((note[a] - note[r]) % 12 + 12) % 12; };
    for (int k = 0; k < n; ++k)
      for (int N = 1; N <= 32; ++N) {
        const double fk = note[k] - 12 * std::log2(double(N));  // F, as a (fractional) MIDI note
        double cost = 0;
        bool ok = true;
        for (int j = 0; j < n && ok; ++j) {
          const double ratio = std::exp2((note[j] - fk) / 12);
          h[j] = std::max(1, int(std::lround(ratio)));
          const double dev = 1200 * std::log2(h[j] / ratio);
          ok = h[j] <= 64 && std::fabs(dev) <= kMaxCents;
          cost += (dev / 20) * (dev / 20) + std::log2(double(h[j])) + (h[j] % 7 == 0 ? 1.0 : 0.0);
        }
        if (!ok) continue;
        // Chords over a root r among the notes.
        double bonus = 0;
        for (int r = 0; r < n; ++r) {
          bool p5 = false, M3 = false, m3 = false, m7 = false;
          for (int o = 0; o < n; ++o) {
            p5 |= pc(o, r) == 7;
            M3 |= pc(o, r) == 4;
            m3 |= pc(o, r) == 3;
            if (pc(o, r) == 10) {  // the seventh on a harmonic 7 x 2^k
              int ho = h[o];
              while (ho % 2 == 0) ho /= 2;
              m7 |= ho == 7;
            }
          }
          int hr = h[r];
          while (hr % 2 == 0 && hr > 1) hr /= 2;
          const int odd = hr;  // h_r = odd x 2^k
          // Both thirds, an octave or more apart: the higher one is heard as
          // the overtone. The major above: a minor chord, 10 : 12 : 25 (r / 10);
          // the minor above: a major one, 8 : 10 : 19 (r / 8; 2.375 for 2.4).
          bool majorAbove = false, minorAbove = false;
          for (int o1 = 0; o1 < n; ++o1)
            for (int o2 = 0; o2 < n; ++o2)
              if (pc(o1, r) == 4 && pc(o2, r) == 3) {
                majorAbove |= note[o1] - note[o2] >= 13;
                minorAbove |= note[o2] - note[o1] >= 11;
              }
          double b = 0;
          if (majorAbove && !minorAbove) b = odd == 5 && h[r] >= 10 ? 4 : 0;
          else if (minorAbove && !majorAbove) b = odd == 1 && h[r] >= 8 ? 4 : 0;
          else if (p5 && M3 && odd == 1 && h[r] >= 4) b = 4;
          else if (p5 && m3 && !M3 && odd == 5 && h[r] >= 10) b = 4;
          else if (m7 && !m3 && odd == 1 && h[r] >= 4) b = 2.5;  // a bare seventh as 7/4
          else if (p5 && odd == 1 && h[r] >= 2) b = 1.5;
          bonus = std::max(bonus, b);
        }
        cost -= bonus;
        if (cost < best) {
          best = cost;
          vp = true;
          vpRoot = k;
          vpN = N;
          for (int j = 0; j < n; ++j) {
            vpH[j] = h[j];
            vpCents[j] = 1200 * std::log2(h[j] / std::exp2((note[j] - fk) / 12));
          }
        }
      }
  }
  // How clear each note's pitch is (its sound's harmonicity, blurred by its
  // vibrato: the usual live 0.05 x0.67), and how far it may be corrected:
  // the pads and the effects (a shimmer, an inharmonic spectrum) and any
  // sound this unclear at most 11 c; a clean tone the full kMaxCents (from
  // clarity 0.95; 0.75 and under: 11).
  double clar[64], capC[64];
  for (int i = 0; i < n; ++i) {
    const Performer& p = f_[idx[i]].v->player();
    const Instrument& in = f_[idx[i]].v->instrument();
    double h = in.circuit() ? leadClarity(in) : in.oneVoice() ? 0.9 : 1.0;
    h /= 1 + p.vibrato() / 0.1;
    clar[i] = h;
    const bool pad = std::strcmp(in.family, "pad") == 0 || std::strcmp(in.family, "fx") == 0;
    capC[i] = pad ? 11.0 : 11 + (kMaxCents - 11) * std::clamp((h - 0.75) / 0.2, 0.0, 1.0);
  }
  // The highest note and its pull to equal temperament (above, in solve).
  int top = -1;
  double topPull = 0;
  {
    static const double kTopPull = knob("PJ_TOPPULL", 1);
    for (int i = 0; i < n; ++i)
      if (top < 0 || note[i] > note[top]) top = i;
    if (n < 2 || kTopPull <= 0) top = -1;
    if (top >= 0) topPull = kTopPull * (0.4 + 2.5 * (1 - clar[top]));
  }
  // The brass section (spectral_): each pair pulled by its partials, as the organ's keys are
  // (src/organ.cc justSolve): every two partials within 36 c of each other beat, and pull the
  // interval to where they meet, by the weaker one's level (the beating's depth). Brass players
  // tune a held chord so: its overtones lock, a major third the fifth partial of its root (-14 c),
  // a seventh the seventh where the root's spectrum reaches it. The spectra: harmonics level to
  // the instrument's cut-off, 12 dB an octave above it (measured on the models at mf: the
  // trumpet's about 1.2 kHz, the trombone's 500 Hz, the horn's 450 Hz, the tuba's 250 Hz; the
  // dynamics move them little), each normalised to its power.
  // (each render thread its own: -play renders the parts in a pool, and one shared array let two
  // sections overwrite each other's pulls)
  static thread_local double specW[64][64], specD[64][64];
  if (spectral_) {
    static const double kWin = knob("PJ_BRASS_JI_WINDOW", 36), kSpecW = knob("PJ_BRASS_JI_W", 1.0);
    std::vector<std::pair<double, double>> spec[64];  // (log2 of the harmonic number, level)
    for (int i = 0; i < n; ++i) {
      const char* nm = f_[idx[i]].v->instrument().name;
      const double fc = std::strstr(nm, "trumpet") ? 1200 : std::strstr(nm, "trombone") ? 500
                        : std::strstr(nm, "horn") ? 450 : std::strstr(nm, "tuba") ? 250 : 800;
      const double f0 = 440 * std::exp2((note[i] - 69) / 12.0);
      double pw = 0;
      for (int k = 1; k <= 16 && k * f0 < 6000; ++k) {
        const double r = k * f0 / fc, w = 1 / (1 + r * r);
        spec[i].push_back({std::log2(double(k)), w});
        pw += w * w;
      }
      for (auto& q : spec[i]) q.second /= std::sqrt(pw);
    }
    for (int i = 0; i < n; ++i)
      for (int j = 0; j < n; ++j) {
        specW[i][j] = specD[i][j] = 0;
        double sw = 0, sd = 0;
        for (auto& a : spec[i])
          for (auto& bq : spec[j]) {
            const double delta = 1200 * (bq.first + (note[j] - note[i]) / 12.0 - a.first);
            if (std::fabs(delta) > kWin) continue;
            const double ww = std::min(a.second, bq.second) * std::exp(-(delta / 20) * (delta / 20));
            sw += ww;
            sd -= ww * delta;  // (c_j - c_i that makes them meet)
          }
        if (sw > 1e-6) {
          specW[i][j] = kSpecW * sw;
          specD[i][j] = sd / sw;
        }
      }
  }
  bool pin[64] = {};
  double pinTo[64] = {}, c[64];
  bool meanOn = true;  // the young's mean held at 0 (dropped once an old note is at its limit)
  auto solve = [&]() {
    double A[64][64] = {}, b[64] = {};
    for (int i = 0; i < n; ++i) {
      Slot& s = f_[idx[i]];
      const bool known = s.tunedNote == note[i];
      double l, a;
      // (The winds by ear, src/windear.cc: each anchor about the voice's band pull ba, moved by as
      // much as the pull has since it was last solved, bs; without the band both 0.)
      const double ba = listens() ? s.band : 0.0, bs = listens() ? s.bandSolved : 0.0;
      if (pin[i]) { l = 1e6; a = pinTo[i]; }
      else if (young[i]) { l = kToTempered; a = known ? s.cents + ba - bs : ba; }
      else if (oldStay) { l = kStay; a = ba + (s.cents - bs) * decay; }
      else { l = kToTempered; a = s.cents + ba - bs; }  // the old minority: free, near where it is
      A[i][i] += l;
      b[i] += l * a;
    }
    // The highest note tuned less: pulled to equal temperament (the chord's
    // justness found more by the notes under it), the more so the less
    // clearly harmonic its sound (a shimmer, a vibrato, an inharmonic
    // spectrum: there is less of a pitch to lock): 0.4 for a clean tone up to
    // 2.9 (the pairs' weights are 0.05..1). PJ_TOPPULL scales it (0: none).
    if (top >= 0) {
      A[top][top] += topPull;
      // (its target: 0 c)
    }
    if (ny > 0 && !oldStay && meanOn)  // kMean (sum of the young's c / ny)^2: their mean at 0
      for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
          if (young[i] && young[j]) A[i][j] += kMean / (double(ny) * ny);
    // (The winds by ear: the young's mean and the top note pulled to their band pulls, not 0 c.)
    if (listens()) bandRhs(n, idx, young, ny, ny > 0 && !oldStay && meanOn ? kMean : 0.0, top, topPull, b);
    for (int i = 0; i < n; ++i)
      for (int j = 0; j < n; ++j) {
        if (note[j] <= note[i] && !(note[j] == note[i] && j > i)) continue;
        const int semis = note[j] - note[i];
        const Just& J = kJust[semis % 12];
        double d = J.cents, wJ = J.weight;
        if (vp) {
          d = vpCents[j] - vpCents[i];
          wJ = std::max(wJ, 0.3);
        } else if (seventh(j, i, &d)) {
          wJ = std::max(wJ, kJust[10].weight);
        }
        double w = wJ / (1 + 0.5 * (semis / 12));
        if (spectral_ && specW[i][j] > 0) {  // (the partials that meet, above)
          w = specW[i][j];
          d = specD[i][j];
        }
        // c_j - c_i = d
        A[i][i] += w; A[j][j] += w; A[i][j] -= w; A[j][i] -= w;
        b[j] += w * d; b[i] -= w * d;
      }
    // Gaussian elimination (A is symmetric positive definite).
    for (int k = 0; k < n; ++k)
      for (int r = k + 1; r < n; ++r) {
        const double f = A[r][k] / A[k][k];
        for (int cc = k; cc < n; ++cc) A[r][cc] -= f * A[k][cc];
        b[r] -= f * b[k];
      }
    for (int k = n - 1; k >= 0; --k) {
      double v = b[k];
      for (int jj = k + 1; jj < n; ++jj) v -= A[k][jj] * c[jj];
      c[k] = std::clamp(v / A[k][k], -kMaxCents, kMaxCents);
    }
  };
  solve();
  bool again = false;
  for (int i = 0; i < n; ++i) {
    const Slot& s = f_[idx[i]];
    if (young[i] || s.tunedNote != note[i]) continue;
    const double lim = std::clamp(c[i], s.cents - kMaxMove_, s.cents + kMaxMove_);
    if (lim != c[i]) { pin[i] = true; pinTo[i] = lim; again = true; }
  }
  // A note past its correction limit (capC: the unclear sounds' 11 c): pinned
  // there, and the others solved again around it.
  for (int i = 0; i < n; ++i)
    if (!pin[i] && std::fabs(c[i]) > capC[i]) {
      pin[i] = true;
      pinTo[i] = std::clamp(c[i], -capC[i], capC[i]);
      again = true;
    }
  // An old note at its limit: it cannot meet the young halfway, so the
  // young fit it (the intervals before their mean on 0 c; the healing brings
  // the chord back to 0 c afterwards).
  if (again) {
    meanOn = false;
    solve();
    // (Solved around the pins, another may now pass its limit: pinned too, at
    // most once each.)
    for (int pass = 0; pass < n; ++pass) {
      bool more = false;
      for (int i = 0; i < n; ++i)
        if (!pin[i] && std::fabs(c[i]) > capC[i]) {
          pin[i] = true;
          pinTo[i] = std::clamp(c[i], -capC[i], capC[i]);
          more = true;
        }
      if (!more) break;
      solve();
    }
  }
  for (int i = 0; i < n; ++i) {
    Slot& s = f_[idx[i]];
    s.cents = c[i];
    s.tunedNote = note[i];
    if (listens()) { s.bandSolved = s.band; s.sent = c[i] * jiScale_; }  // (src/windear.cc)
    s.v->player().setTuning(c[i] * jiScale_);
  }
  if (n > 1 && !heal && std::getenv("PJ_TUNEDBG")) {  // (also a quiet ensemble's, the brass section's)
    std::string d = "tuned:";
    for (int i = 0; i < n; ++i) d += strf(" %s%d %+.1f", name(note[i]), note[i] / 12 - 1, c[i]);
    say(stderr, "%s\n", d.c_str());
  }
  if (n > 1 && !heal && !quiet_ && !(same && bandSolve_)) {
    std::string d = "tune:";
    for (int i = 0; i < n; ++i) d += strf(" %s%d %+.0f", name(note[i]), note[i] / 12 - 1, c[i]);
    say(stderr, "%s\n", d.c_str());
    if (vp) {  // (its own line: tools/test.py reads the notes on the tune line)
      d = strf("virtual pitch: %s%d / %d, harmonics", name(note[vpRoot]), note[vpRoot] / 12 - 1, vpN);
      for (int i = 0; i < n; ++i) d += strf(" %d", vpH[i]);
      say(stderr, "%s\n", d.c_str());
    }
  }
}

bool Ensemble::wantsOutside() const {
  if (!rooms_[0] && !rooms_[1] && !rooms_[2]) return false;  // (played without a room: no air to share)
  for (const auto& s : f_)
    if (s.v && std::strcmp(s.v->instrument().family, "piano") == 0) return true;
  return false;
}

void Ensemble::render(float* left, float* right, int n) {
  CompassScope compassScope(&compass_);  // (a key a player takes up later, a stroke's hold)
  if (choir_) { choirRender(left, right, n); return; }
  if (brass_) { brassRender(left, right, n); return; }
  if (strings_) { sectRender(left, right, n); return; }
  if (!kids_.empty()) { hitRender(left, right, n); return; }
  // In blocks of Room::kBlock (the room's coupling step), queued.
  for (int done = 0; done < n;) {
    if (qPos_ >= qL_.size()) {
      qL_.assign(Room::kBlock, 0.0f);
      qR_.assign(Room::kBlock, 0.0f);
      qPos_ = 0;
      block(qL_.data(), qR_.data(), Room::kBlock);
    }
    const int m = std::min(n - done, int(qL_.size() - qPos_));
    std::copy(qL_.begin() + qPos_, qL_.begin() + qPos_ + m, left + done);
    std::copy(qR_.begin() + qPos_, qR_.begin() + qPos_ + m, right + done);
    qPos_ += m;
    done += m;
  }
}

void Ensemble::render(float* out, int n) {
  monoOut_.resize(n);
  render(out, monoOut_.data(), n);
  for (int i = 0; i < n; ++i) out[i] = 0.5f * (out[i] + monoOut_[i]);
}

void Ensemble::block(float* left, float* right, int n) {
  if (offs_ > 0)
    for (int k = 0; k < 128; ++k)
      if (offAt_[k] >= 0 && now_ >= offAt_[k]) {
        offAt_[k] = -1;
        --offs_;
        if (owner_[k] >= 0) release(k);
      }
  if (f_.size() > 1) split();
  // (The winds by ear, src/windear.cc: a pull moved enough asks the section to solve again.)
  const bool ear = listens();
  if (ear && bandEar(n / 48000.0) && f_.size() > 1 && ji_) bandSolve_ = true;
  if ((f_.size() > 1 && ji_) || chordTuned_) retune();
  bandSolve_ = false;
  if (ear) bandSend();
  // How many lines: the most seen lately, back down after kForget with fewer.
  const int h = holding();
  if (h >= lines_) {
    calm_ = 0;
    if (h > lines_) lines_ = h;
  } else if ((calm_ += n / 48000.0) > kForget) {
    calm_ = 0;
    lines_ = std::max(1, h);
  }
  {  // Who is playing: holding a key, or did within kForget. Print changes.
    who_.clear();
    ins_.clear();  // (rank, name), low to high
    for (const Slot& s : f_)
      if (s.held || now_ - s.lastOff < kForget) {
        const char* nm = s.v->instrument().name;
        ins_.push_back({s.rank, std::strncmp(nm, "flute", 5) == 0 ? "flute" : nm});
      }
    std::stable_sort(ins_.begin(), ins_.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (size_t i = 0; i < ins_.size();) {
      size_t j = i;
      while (j < ins_.size() && std::strcmp(ins_[j].second, ins_[i].second) == 0) ++j;
      if (!who_.empty()) who_ += ", ";
      if (j - i > 1) { who_ += std::to_string(j - i); who_ += " x "; }
      who_ += ins_[i].second;
      i = j;
    }
    if (who_.empty()) who_ = "none";
    if (who_ != playing_) {
      if (who_ != "none" && !quiet_) say(stderr, "playing: %s\n", who_.c_str());
      playing_ = who_;
    }
  }
  const int nf = int(f_.size());
  buf_.resize(nf);
  int playing = 0, sounding = 0;
  std::vector<int>& go = go_;
  go.clear();
  bool circuits = true;
  for (int i = 0; i < nf; ++i) {
    Slot& s = f_[i];
    buf_[i].assign(n, 0.0f);
    circuits &= s.v->instrument().circuit();
    // Without a room, a flute silent for a while is not computed (its tail
    // has died away); in a room every flute listens. (Circuits always run:
    // their oscillators never stop, and they share a board.)
    // (a string instrument rings on after the bow or the finger has left it: a plucked bass for
    // seconds)
    const double idle = s.v->instrument().kind == Kind::kString ? 6.0 : kIdle;
    if (s.active && !s.held && !s.v->player().busy() && now_ - s.lastOff > idle) s.active = false;
    if (i == feedSlot_ || i == feedSlot2_) s.active = true;  // (a sound from elsewhere is heard from this place: setFeed)
    sounding += s.active;
  }
  // (Every flute there is: a section's players all (a roster: each a seat on the stage); of a
  // part's voices as many as it has players, its lines. The voices beyond those are there for
  // the notes' tails, not instruments on the stage: silent, they are not computed. A part of two
  // flutes held 22 voices and computed 22 bores. PJ_LISTEN_ALL=1: all of them.)
  static const bool kListenAll = knob("PJ_LISTEN_ALL", 0) != 0;
  // (PJ_ROSTER_LISTEN=0: a roster's silent players are not computed either: they no longer ring
  // along with the hall, an experiment for the string sections' cost)
  static const bool kRosterListen = knob("PJ_ROSTER_LISTEN", 1) != 0;
  int listeners = kListenAll || (!pool_ && kRosterListen) ? nf : pool_ ? std::max(0, lines_ - sounding) : 0;
  for (int i = 0; i < nf; ++i) {
    Slot& s = f_[i];
    if (!s.active && nf > 1 && !s.v->instrument().circuit()) {
      if (!room_ || listeners <= 0) continue;
      --listeners;
    }
    go.push_back(i);
  }
  // Circuits on one board couple sample by sample (wires, rail, ground):
  // render them interleaved, 4 samples at a time.
  const int step = circuits ? 4 : n;
  static const bool kVoicePar = knob("PJ_VOICE_THREADS", 1) > 0;
  // (the gains of the block to come, before it is played: a player may give back what a sound not its note's loses)
  if (velGain_)
    for (Slot& s : f_) {
      if (s.vgBody > 0) {  // (bodyNext: the attack's accent held a moment, then let go to the body)
        static const double kHold0 = knob("PJ_VELBODY_HOLD", 0.04), kTau0 = knob("PJ_VELBODY_TAU", 0.1);
        const double kHold = s.vgHold >= 0 ? s.vgHold : kHold0, kTau = s.vgDecay > 0 ? s.vgDecay : kTau0;  // (a sforzando's own)
        const double age = now_ - s.vgAt, w = age < kHold ? 1.0 : std::exp(-(age - kHold) / kTau);
        // (a body planned over the note, bodyCourseNext: its gain moving along the course, the velocity's own between steps)
        double body = s.vgBody;
        if (s.course.on()) {
          static const double kLead = knob("PJ_BELL_LEAD", 0.04);  // (led by the gain's own lag, vgTau)
          const double v = std::clamp(s.vgVel + s.course.at(age + kLead), 1.0, 127.0);
          const int v0 = int(v), v1 = std::min(127, v0 + 1);
          const double g0 = velocityGainDb(s.v->instrument(), v0, s.vgPitch), g1 = velocityGainDb(s.v->instrument(), v1, s.vgPitch);
          body = fastPow(10.0, (g0 + (g1 - g0) * (v - v0)) / 20);
        }
        s.vgTo = body + (s.vgFull - body) * w;
        if (w < 1e-3 && !(s.course.on() && age < s.course.len)) s.vgTo = body, s.vgBody = 0;
      }
      // (A recorder is 25-30 dB louder at its top than at its bottom, and its keys' gains undo that
      // (src/gmkeys_data.h): the gain rises no faster than the note before dies away, or a leap down
      // sounds the old note's ring at the low one's gain, a burst of up to 17 dB; it falls at once, the
      // new note above speaking as it does. In dB a second, PJ_RECORDER_GAINUP after PJ_RECORDER_GAINWAIT s.)
      if (std::strcmp(s.v->instrument().family, "recorder") == 0) {
        static const double up = knob("PJ_RECORDER_GAINUP", 200), down = knob("PJ_RECORDER_GAINDOWN", 3000), wait = knob("PJ_RECORDER_GAINWAIT", 0.03);
        const double to = std::max(1e-9, s.vgTo * s.sg), dt = n / 48000.0, was = std::max(1e-9, s.vg);
        if (to < was) s.vg = std::max(to, was * fastPow(10.0, -down * dt / 20));
        else if (now_ - s.vgAt >= wait) s.vg = std::min(to, was * fastPow(10.0, up * dt / 20));
        continue;
      }
      s.vg += (1 - std::exp(-n / 48000.0 / s.vgTau)) * (s.vgTo * s.sg - s.vg);
    }
  for (int i : go) f_[i].v->player().outputGain(f_[i].vg);
  for (int i : go) f_[i].v->player().blockStart();  // (one at a time: what each shows its section for this block)
  if (!circuits && kVoicePar && go.size() > 1) {
    // Each voice on its own until the room couples them (next block): side by side on the shared
    // pool (src/parallel.h), each into its own buffer, mixed below in their order as before.
    TaskPool::shared().run(int(go.size()), [&](int k) {
      Slot& s = f_[go[k]];
      s.v->render(buf_[go[k]].data(), n, room_ ? s.room.data() : nullptr);
    });
  } else {
    for (int j = 0; j < n; j += step) {
      const int m = std::min(step, n - j);
      for (int i : go) {
        Slot& s = f_[i];
        s.v->render(buf_[i].data() + j, m, room_ ? s.room.data() + j : nullptr, j > 0);
      }
    }
  }
  if (feedSlot_ >= 0 && feedSlot_ < nf && feed_) feed_(buf_[feedSlot_].data(), n);  // (instead of the player there)
  if (feedSlot_ >= 0 && feedSlot_ < nf && feed_ && feedShare_ != 1) {
    for (int j = 0; j < n; ++j) buf_[feedSlot_][j] *= feedShare_;
    if (feedSlot2_ >= 0 && feedSlot2_ < nf) std::copy(buf_[feedSlot_].begin(), buf_[feedSlot_].begin() + n, buf_[feedSlot2_].begin());
  }
  static const bool kPreKey = knob("PJ_SYNTH_PREKEY", 0) > 0;
  const bool hush = !keyed_ && !kPreKey;  // (a circuit or a tonewheel organ before its part's first key: nothing out, src/ensemble.h)
  if (hush)
    for (int i : go)
      if (silentBeforeKey(f_[i].v->instrument())) std::fill(buf_[i].begin(), buf_[i].begin() + n, 0.0f);
  for (int i : go) playing += f_[i].v->player().busy();
  if (room_ && mover_) {
    double e = 0;
    for (int i : go)
      for (int j = 0; j < n; ++j) e += double(buf_[i][j]) * buf_[i][j];
    const LapPose& p = mover_->step(n / 48000.0, e / n, false, false);
    if (std::fabs(p.side - bodySet_.side) + std::fabs(p.ahead - bodySet_.ahead) + std::fabs(p.lift - bodySet_.lift) > 0.0005 ||
        std::fabs(p.turn - bodySet_.turn) + std::fabs(p.bow - bodySet_.bow) + std::fabs(p.neck - bodySet_.neck) > 0.0025) {
      bodySet_ = p;
      const double at[3] = {p.side, p.ahead, p.lift};
      ++bodySeq_;
      for (Slot& s : f_)
        if (s.v->model().beamBands() > 0) s.v->model().setBellPose(bodyRest_ + p.bow, p.turn, at);
    }
  }
  if (room_) {
    // To pressure at 1 m (Pa) for the room; the listener's microphones keep
    // each instrument's balance (its gain).
    const float k = float(f_[0].v->model().outScale());
    srcBuf_.resize(size_t(nf) * n);
    srcPtr_.resize(nf);
    atPtr_.resize(nf);
    lg_.resize(nf);
    std::vector<const float*>& src = srcPtr_;
    std::vector<float*>& at = atPtr_;
    std::vector<float>& lg = lg_;
    for (int i = 0; i < nf; ++i) {
      // (The voice's output carries its gain and its level trim: both are
      // the listener's, not the air's. Left in, a quiet instrument trimmed
      // up (the tuba: +10 dB) put 3x its pressure into the room, and the
      // room 3x that back on its neighbours' bells: several tubas in a
      // studio rang up an oscillation at 5.8 kHz.)
      // (The grand: its microphones stand 65 cm over the strings and hear
      // little of what the open lid and the case send into the room: the
      // room gets 1 dB more of it than of the others, PJ_PIANO_REVERB.)
      // (The Baroque flute: the model's small embouchure radiates ~10 dB less than its Boehm flute,
      // where the real one is a few dB softer; trimmed up to be heard, it stood as if miked close,
      // dry, out of the room. Its sound sent into the room PJ_BAROQUE_FLUTE_REVERB dB more (6).)
      static const float kGrand = float(fastPow(10.0, knob("PJ_PIANO_REVERB", 1.0) / 20));
      static const float kTraverso = float(fastPow(10.0, knob("PJ_BAROQUE_FLUTE_REVERB", 6.0) / 20));
      static const float kBandBass = float(fastPow(10.0, knob("PJ_JAZZ_BASS_REVERB", -4.0) / 20));
      const char* nm = f_[i].v->instrument().name;
      const float send = bandBass(f_[i].v->instrument()) ? kBandBass : std::strcmp(nm, "grand-piano") == 0 ? kGrand : std::strcmp(nm, "baroque-flute") == 0 ? kTraverso : cymbalSend(f_[i].v->instrument());
      float make = 1;
      const int rc = reverbChannel(f_[i].v->instrument());
      const float gTrim = float(f_[i].v->outputGain());
      const float lead = rooms_[rc] ? leadBassSend(f_[i].v->instrument(), *rooms_[rc], gTrim, &make) : 1.0f;
      f_[i].roomMake = make;
      const float g = gTrim / (send * lead);
      // (Velocity's gain is the player's: the room hears it too, early and
      // late. It is at most +6 dB, velocityGainDb.)
      // (an instrument with its own late field, the organ's nave: nothing)
      const float gs = f_[i].v->ownLate() ? 0.0f : float(f_[i].vg) * upDownMake(f_[i].v->instrument()) * make / (g * k);
      for (int j = 0; j < n; ++j) srcBuf_[size_t(i) * n + j] = buf_[i][j] * gs;
      src[i] = &srcBuf_[size_t(i) * n];
      at[i] = f_[i].room.data();
      // (an instrument making its own early sound, the organ's pipes each
      // through the church: the room adds only its late field)
      lg[i] = f_[i].v->ownEarly() ? 0.0f : g;
      if (i == feedSlot_ || i == feedSlot2_) lg[i] *= feedNear_;  // (its close microphone: setFeed)
      // (the fed singer's ring aimed upwards, Tube::ringOn: its parts are the sound as the room's source has it)
      if ((i == feedSlot_ || i == feedSlot2_) && feed_ && f_[i].v->model().ringed()) {
        // (turned with the singer: its turn and nod, JazzSinger::pose)
        if (double down, side; feedPose_ && feedPose_(&down, &side)) f_[i].v->model().setRingPose(down, side);
        ringBuf_.resize(size_t(n));
        const float gr = make / g;  // (the parts take vg, the up-down make and 1 / k themselves, below)
        for (int j = 0; j < n; ++j) ringBuf_[size_t(j)] = buf_[i][j] * gr;
        // (the chest apart, at its own place: JazzSinger::chestBlock; halved as the voice is between two seats)
        const float* ch = feedChest_ && f_[i].v->model().ringChest() ? feedChest_() : nullptr;
        if (ch) {
          chestBuf_.resize(size_t(n));
          const float gc = gr * feedShare_;
          for (int j = 0; j < n; ++j) chestBuf_[size_t(j)] = ch[j] * gc;
        }
        f_[i].v->model().feedRing(ringBuf_.data(), n, ch ? chestBuf_.data() : nullptr);
      }
    }
    // An instrument whose sound differs with direction: its directional parts (three, or eight with the second
    // order: Tube::dipoleParts), to the same scale (the velocity's gain; not the listener's gain and trim, which the
    // voice's output carries and these do not).
    constexpr int kDP = Tube::kDirParts;
    static_assert(kDP == Room::kDirParts, "the room takes as many directional parts as a model gives");
    dipSrc_.assign(size_t(kDP) * nf, nullptr);
    std::vector<const float*>& dipSrc = dipSrc_;
    dipBuf_.resize(size_t(kDP) * nf * n);
    for (int i : go)
      if (f_[i].v->dipoleAxes())
        for (int d = 0, nd = std::min(kDP, f_[i].v->dipoleParts()); d < nd; ++d)
          if (const float* p = f_[i].v->dipole(n, d); p && !(hush && silentBeforeKey(f_[i].v->instrument()))) {
            float* o = &dipBuf_[(size_t(kDP) * i + d) * n];
            const float gd = float(f_[i].vg) * upDownMake(f_[i].v->instrument()) / k;
            for (int j = 0; j < n; ++j) o[j] = p[j] * gd;
            dipSrc[size_t(kDP) * i + d] = o;
          }
    for (int c = 0; c < 3; ++c) {
      if (!rooms_[c]) continue;
      sc_.clear();
      ac_.clear();
      gc_.clear();
      dc_.clear();
      std::vector<const float*>& sc = sc_;
      std::vector<float*>& ac = ac_;
      std::vector<float>& gc = gc_;
      std::vector<const float*>& dc = dc_;
      for (int i : roomSlots_[c]) {
        sc.push_back(src[i]);
        ac.push_back(at[i]);
        gc.push_back(lg[i]);
        for (int d = 0; d < kDP; ++d) dc.push_back(dipSrc[size_t(kDP) * i + d]);
        // (the top's beam where the player has turned it now: Tube::dipoleBeam)
        if (const float* bm = f_[i].v->dipoleBeam()) rooms_[c]->setBeamAxis(int(gc.size()) - 1, bm + 2);
        // (where its player has gone with it: Tube::wentTo, a millimetre at a time)
        if (const float* w = f_[i].v->dipoleAxes() ? f_[i].v->model().wentTo() : nullptr) {
          float* had = f_[i].went;
          if (std::fabs(w[0] - had[0]) + std::fabs(w[1] - had[1]) + std::fabs(w[2] - had[2]) > 0.001f && rooms_[c]->moveSource(int(gc.size()) - 1, w))
            std::copy(w, w + 3, had);
        }
      }
      // (the parts' sound, to the dipoles' scale)
      pc_.assign(size_t(rooms_[c]->partCount()), nullptr);
      std::vector<const float*>& pc = pc_;
      partBuf_.resize(pc.size() * n);
      for (size_t q = 0; q < roomSlots_[c].size(); ++q) {
        const int i = roomSlots_[c][q];
        const int np = f_[i].v->parts();
        if (!np || !std::count(go.begin(), go.end(), i)) continue;
        if (rooms_[c]->partFrom(int(q) + 1) - rooms_[c]->partFrom(int(q)) != np) continue;  // (the room does not know them)
        // (a swaying cymbal's highs into the reverberation where it sends them: PJ_CYM_SWAYREV, 0: not)
        static const bool kSway = knob("PJ_CYM_SWAYREV", 1) > 0;
        int nw = 0;
        if (const float* w = kSway ? f_[i].v->model().sway(&nw) : nullptr) rooms_[c]->setSway(int(q), w, nw);
        if (mover_ && f_[i].v->model().beamBands() <= 0) {
          if (f_[i].carried != bodySeq_) {
            f_[i].carried = bodySeq_;
            carryParts(i);
            rooms_[c]->moveParts(int(q), carryPlace_.data(), carryLobe_.empty() ? nullptr : carryLobe_.data());
          }
        } else if (const int mv = f_[i].v->partsMoved(); mv != f_[i].moved) {  // (aimed anew: the parts' new places)
          f_[i].moved = mv;
          rooms_[c]->moveParts(int(q), f_[i].v->partPlaces(), f_[i].v->partLobes());
        }
        const float gp = float(f_[i].vg) * upDownMake(f_[i].v->instrument()) / k;
        const bool quiet = hush && silentBeforeKey(f_[i].v->instrument());  // (the organ's cabinets before its first key)
        for (int j = 0; j < np; ++j)
          if (const float* p = f_[i].v->part(n, j); p && !quiet) {
            const size_t at = size_t(rooms_[c]->partFrom(int(q)) + j);
            float* o = &partBuf_[at * n];
            for (int t = 0; t < n; ++t) o[t] = p[t] * gp;
            pc[at] = o;
          }
      }
      rooms_[c]->setDipoles(dc.data());
      rooms_[c]->setPartSignals(pc.empty() ? nullptr : pc.data());
      rooms_[c]->process(sc.data(), n, ac.data(), left, right, gc.data());
      rooms_[c]->setDipoles(nullptr);
      rooms_[c]->setPartSignals(nullptr);
    }
    for (int i = 0; i < nf; ++i)
      for (int j = 0; j < n; ++j) at[i][j] *= roomFb_;
    if (outPos_ < outside_.size()) {  // (the other parts' sound, at the pianos only: addOutside)
      const int m = int(std::min<size_t>(size_t(n), outside_.size() - outPos_));
      for (int i = 0; i < nf; ++i)
        if (std::strcmp(f_[i].v->instrument().family, "piano") == 0)
          for (int j = 0; j < m; ++j) at[i][j] += outside_[outPos_ + size_t(j)];
      outPos_ += size_t(n);
    }
    for (int j = 0; j < n; ++j) { left[j] *= k; right[j] *= k; }
    for (int i : go)
      if (f_[i].v->ownEarly()) {  // (through its room's microphones, as the room's own early sound)
        const int c = reverbChannel(f_[i].v->instrument());
        const float mg = rooms_[c] ? rooms_[c]->micGain() : 1.0f;
        const float quiet = hush && silentBeforeKey(f_[i].v->instrument()) ? 0.0f : 1.0f;  // (the organ's cabinets heard from its first key)
        f_[i].v->early(n, left, right, quiet * mg * float(f_[i].vg * f_[i].v->outputGain()));
      }
  } else if (panned_) {
    for (int i = 0; i < nf; ++i) {
      const float gl = float(f_[i].gl * f_[i].vg), gr = float(f_[i].gr * f_[i].vg);
      for (int j = 0; j < n; ++j) {
        left[j] += gl * buf_[i][j];
        right[j] += gr * buf_[i][j];
      }
    }
  } else {
    for (int i = 0; i < nf; ++i) {
      const float g = float(f_[i].vg);
      for (int j = 0; j < n; ++j) left[j] += g * buf_[i][j];
    }
    std::copy(left, left + n, right);
  }
  // An instrument that sounds differently to its two sides (the double bass):
  // its direct sound's difference, to the left and from the right.
  for (int i : go)
    if (!room_)
      for (int j = 0; j < f_[i].v->parts(); ++j) f_[i].v->part(n, j);  // (no room: its sides alone place it)
  for (int i : go)
    if ((room_ && (f_[i].v->ownEarly() || f_[i].v->dipoleAxes() || (f_[i].v->parts() && !f_[i].v->model().sideKept()))) || (hush && silentBeforeKey(f_[i].v->instrument()))) {
      // (its own early sound has its sides, or the room gives each of its paths its own mix of
      // the instrument's directional parts: this one dropped; a circuit's or a tonewheel organ's before its first key)
      f_[i].v->side(n);
    } else if (const float* sd = f_[i].v->side(n)) {
      const float g = float(f_[i].vg) * (room_ ? f_[i].roomMake : 1.0f);
      const float* cg = room_ && rooms_[1] ? rooms_[1]->closeGains() : nullptr;  // (a gated tom's sides with it)
      if (cg) {
        for (int j = 0; j < n; ++j) {
          left[j] += g * cg[j] * sd[j];
          right[j] -= g * cg[j] * sd[j];
        }
        continue;
      }
      for (int j = 0; j < n; ++j) {
        left[j] += g * sd[j];
        right[j] -= g * sd[j];
      }
    }
  // Several flutes add up; keep the sum near one flute's level (1 / sqrt(n)).
  // (PJ_PAD_SUM=1: a pad's or a synth effect's voices sum as a polysynth's VCAs do, each at its own level, a
  // chord louder than one note and a held note not ducked when others land on it: with the evening a held
  // C3 fell 5-10 dB under a five-note chord and came back over ~2 s, review/pads.md. Off until heard.)
  static const bool kPadSum = knob("PJ_PAD_SUM", 1) > 0;
  const bool padSum = kPadSum && !f_.empty() &&
                      (std::strcmp(f_[0].v->instrument().family, "pad") == 0 || std::strcmp(f_[0].v->instrument().family, "fx") == 0);
  // (The synth strings the same: a string machine's keys add on one bus. PJ_STRINGS_SUM dB, their fixed trim: a chord of three
  // as loud as it was; 0 or more: evened as before 2026-12-30.)
  static const double kStringsDb = knob("PJ_STRINGS_SUM", -4.8);
  const bool stringsSum = kStringsDb < 0 && !f_.empty() && f_[0].v->instrument().circuit() && std::strcmp(f_[0].v->instrument().family, "strings") == 0;
  static const double kStringsMix = fastPow(10.0, kStringsDb / 20);
  const double target = mixFixed_ || padSum ? 1.0 : stringsSum ? (mix_ = kStringsMix) : 1 / std::sqrt(std::max(1, playing));
  // Down at once when voices join (~40 ms: no clipping), back up slowly when
  // they leave (~2 s, as a compressor's release): a released note still
  // rings, and turning the others up under its tail is an "umpf" on every
  // key up.
  for (int i = 0; i < n; ++i) {
    mix_ += (target < mix_ ? 0.0005 : 1e-5) * (target - mix_);
    left[i] *= float(mix_);
    right[i] *= float(mix_);
  }
  now_ += n / 48000.0;
}

int Ensemble::resets() const {
  int r = 0;
  for (const Slot& s : f_) r += s.v->model().resets();
  for (const Section& k : kids_) r += k.ens->resets();
  if (clientIdx_ == 0 && shareKid()) r += shareKid()->resets();
  return r;
}

void Ensemble::resetAir() {
  for (Slot& s : f_) s.v->model().resetAir();
  for (Section& k : kids_) k.ens->resetAir();
  if (Ensemble* e = shareKid()) e->resetAir();
}

// A section's new key after its key before: as a voice's in take(), slurred (a key still held) or within the phrase
// (PJ_INTERVAL_TRIM_PHRASE_S after the last key went up), the interval's trim; sectionTrim asks it of the velocity on
// General MIDI's curve.
int Ensemble::sectionTrim(int key, int velocity) {
  return velocity > 0 ? velocityByDb(velocity, sectionTrimDb(key)) : velocity;
}

double Ensemble::sectionTrimDb(int key) {
  static const double kTrimPhrase = knob("PJ_INTERVAL_TRIM_PHRASE_S", 1.0);
  if (key < 0 || key > 127) return 0;
  bool slur = false;
  for (int k = 0; k < 128; ++k) slur |= k != key && ivHeld_[k];
  const double db = ivInst_ && ivLast_ >= 0 && (slur || now_ - ivOff_ < kTrimPhrase) ? intervalTrimDb(*ivInst_, ivLast_, key, slur) : 0.0;
  ivLast_ = key;
  ivHeld_[key] = true;
  return db;
}

void Ensemble::sectionTrimOff(int key) {
  if (key < 0 || key > 127) return;
  ivHeld_[key] = false;
  bool any = false;
  for (int k = 0; k < 128; ++k) any |= ivHeld_[k];
  if (!any) ivOff_ = now_;
}

}  // namespace pajupilli
