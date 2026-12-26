// The orchestra hit (General MIDI 56): a symphony orchestra's tutti stab, played, not a sample.
//
// The sampler's orchestra hit is one recorded chord (the first sfff eighth of the Infernal Dance of
// Stravinsky's Firebird, 1919 suite) moved up and down the keyboard: an octave away the piccolo is a
// bass flute or a whistle, the tuba a trumpet. Here each key is scored for the orchestra instead: the
// key's note in octaves, every section in its own register, as that page is laid out (piccolo, flutes,
// oboes, clarinets, bassoons, horns, trumpets, trombones, tuba, timpani, bass drum, piano, harp, and the
// strings: violins, violas, cellos, basses).
// A section's notes are the key plus its octave offsets, each folded by octaves into the range where
// the section sounds well, so the voicing changes with the key as an orchestrator's would: up the
// keyboard the bass instruments stay in the bass and the piccolo stops climbing.
//
// The orchestra plays as long as the key is held (these are players, not a recording: the chord
// sustains as a tutti would), and at least PJ_HIT_MIN seconds (0.10) for a file's very short note.
// PJ_HIT_LEN > 0: an eighth note instead, the wind, brass and string players stop after that long
// (the hall and the piano's and drum's ring carry on).
// Not only a thump: as on the page, the piccolo and the first flute run up into their note and the piano
// rolls its chord (hitOn).
//
// The strings are the string section of General MIDI 49 (src/stringsect.cc): 26 players, each its own
// instrument, the key's octaves dealt among the violins, violas, cellos and basses in divisi as each
// section's register takes them. The timpani play the key's note in their range, the bass drum is the
// gran cassa (src/kick.cc), struck by hand. Each section plays as far ahead of the beat as its players
// take to speak (a tuba ~35 ms, a horn ~30), so that the tutti lands together; a held hit is a
// sforzando: the attack at the key's velocity, the sustaining players let down to PJ_HIT_BODY (0.75)
// of it within ~0.15 s (bodyNext); but not the piccolo and the first flute, whose run
// is their attack: they hold its last note as it was struck. PJ_HIT_OLD=1: the hit as it was scored before 2026-12-04, on the instruments as they are now (the fiddle, one
// cello, one bass, the taiko; no harp or timpani; all at once; held at the key's velocity).
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <mutex>
#include <string>
#include <vector>

#include "bassinst.h"
#include "ensemble.h"
#include "knob.h"

namespace pajupilli {

namespace {

const NoteInfo kHitNotes[128] = {
#define N {"", 1}
#define N8 N, N, N, N, N, N, N, N
    N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8
#undef N8
#undef N
};
const Design kHitDesign = {nullptr, 0, nullptr, 0, kHitNotes, 0, 0, false, nullptr, 0, {}, {}};

// A section: its instrument, how many players, their notes as semitones from the key (each folded by
// octaves into lo..hi, sounding), its weight in the mix, and whether its players stop with the eighth.
struct SectionDef {
  const char* inst;
  int players;
  int offs[6];
  int nOffs;
  int lo, hi;
  double gain;
  bool stops;
  bool run = false;   // slurs a quick figure up into its note (the page's grace notes)
  bool roll = false;  // rolls its chord from the bottom
  double ahead = 0;   // its players' speaking time: so much before the beat (s)
  int fixedKey = -1;  // a drum: this key always
};
// (before 2026-12-04, PJ_HIT_OLD=1)
const SectionDef kOldSections[] = {
    {"piccolo", 1, {36}, 1, 81, 103, 0.5, true, true},
    {"flute", 1, {24}, 1, 72, 96, 0.7, true, true},
    {"flute", 1, {12}, 1, 67, 91, 0.7, true},
    {"oboe", 2, {12, 24}, 2, 60, 84, 0.7, true},
    {"clarinet", 2, {12, 0}, 2, 52, 82, 0.7, true},
    {"bassoon", 2, {-12, -24}, 2, 34, 60, 0.8, true},
    {"horn", 2, {0, -12}, 2, 43, 72, 1.4, true},
    {"trumpet", 2, {12, 0}, 2, 55, 82, 1.0, true},
    {"trombone", 2, {0, -12}, 2, 40, 70, 1.0, true},
    {"tuba", 1, {-24}, 1, 28, 52, 1.4, true},
    {"fiddle-waveguide", 1, {24, 12, 0}, 3, 55, 93, 1.4, true},
    {"cello", 1, {0, -12}, 2, 36, 69, 1.0, true},
    {"contrabass", 1, {-24}, 1, 28, 52, 1.0, true},
    {"grand-piano", 1, {-24, -12, 0, 12, 24}, 5, 24, 103, 0.4, false, false, true},
    {"taiko", 1, {-24}, 1, 26, 37, 0.7, false},
};
// The speaking times (ahead) measured dry on each section alone, from the key to half its level (the
// brass, the bassoons, the basses); the strings' entries are the section's own (stringsect.cc). The gains
// balance the families as the page's sfff does, measured K-weighted (as LUFS) over each hit's first 0.3 s, dry:
// (one key and velocity, not written down: the voicing changes with the key, and the balance with it)
// the brass loudest, the strings 1 dB and the woodwinds 6 dB under them, the timpani 8 and the bass drum 10
// under (the chord's floor), the piano and the harp 12 under (a colour; the piano had been 0.5 dB over the brass).
const SectionDef kSections[] = {
    {"piccolo", 1, {36}, 1, 81, 103, 0.55, true, true},
    {"flute", 1, {24}, 1, 72, 96, 0.77, true, true},
    {"flute", 1, {12}, 1, 67, 91, 0.77, true},
    {"oboe", 2, {12, 24}, 2, 60, 84, 0.77, true},
    {"clarinet", 2, {12, 0}, 2, 52, 82, 0.77, true},
    {"bassoon", 2, {-12, -24}, 2, 34, 60, 0.88, true, false, false, 0.008},
    {"horn", 2, {0, -12}, 2, 43, 72, 1.4, true, false, false, 0.028},
    {"trumpet", 2, {12, 0}, 2, 55, 82, 1.0, true, false, false, 0.015},
    {"trombone", 2, {0, -12}, 2, 40, 70, 1.0, true, false, false, 0.024},
    {"tuba", 1, {-24}, 1, 28, 52, 1.4, true, false, false, 0.036},
    {"strings", 1, {24, 12, 0, -12, -24, -36}, 6, 28, 100, 1.4, true},
    {"timpani", 1, {-12}, 1, 40, 55, 0.41, false},
    {"concert-bass-drum", 1, {0}, 1, 0, 127, 0.54, false, false, false, 0, 36},
    {"grand-piano", 1, {-24, -12, 0, 12, 24}, 5, 24, 103, 0.095, false, false, true},
    {"harp", 1, {-12, 0, 12, 24}, 4, 36, 91, 0.18, false},
};

// (the table's one row that is a whole section, played by an Ensemble of its own)
bool isStringSection(const Instrument& in) { return std::strcmp(in.name, "strings") == 0; }

struct ScopedShareStrings {
  static std::mutex& mu() {
    static std::mutex m;
    return m;
  }
  std::unique_lock<std::mutex> lock_;
  bool prev_;
  explicit ScopedShareStrings(bool on) : lock_(mu()), prev_(Ensemble::shareStrings(on)) {}
  ~ScopedShareStrings() { Ensemble::shareStrings(prev_); }
  ScopedShareStrings(const ScopedShareStrings&) = delete;
  ScopedShareStrings& operator=(const ScopedShareStrings&) = delete;
};

}  // namespace

extern const Instrument kOrchestraHit = {"orchestra-hit", 0, 24, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0,
                                         Kind::kModal, &kHitDesign, "orchestra"};

// The string ensembles (General MIDI 49, 50; src/stringsect.cc): E1 .. G7, sounding.
extern const Instrument kStringEnsemble1 = {"strings", 0, 28, 103, 1, 1, 1, 48000, 0, false, false, 0, 1.0,
                                            Kind::kModal, &kHitDesign, "orchestra"};
extern const Instrument kStringEnsemble2 = {"slow-strings", 0, 28, 103, 1, 1, 1, 48000, 0, false, false, 0, 1.0,
                                            Kind::kModal, &kHitDesign, "orchestra"};
// ... and the same section in tremolo (GM 45: every bow shaking back and forth, each player on its
// own clock) and pizzicato (GM 46: every key plucked at once by every seat, never bowed: the
// fingertip's pad over the fingerboard's end, the double basses' jazz pull; src/bassinst.cc pizzKey).
// (Their Instrument is a placeholder: -note, -scale and -seq play the section, src/main.cc.)
extern const Instrument kStringTremolo = {"tremolo-strings", 0, 28, 103, 1, 1, 1, 48000, 0, false, false, 0, 1.0,
                                          Kind::kModal, &kHitDesign, "orchestra"};
extern const Instrument kStringPizzicato = {"pizzicato-strings", 0, 28, 103, 1, 1, 1, 48000, 0, false, false, 0, 1.0,
                                            Kind::kModal, &kHitDesign, "orchestra"};

void Ensemble::initOrchestra(const RoomSpec* room) {
  const bool kOld = knob("PJ_HIT_OLD", 0) > 0;
  // (the whole hit as loud as before 2026-12-04, K-weighted over the first 0.3 s: the level tables were fitted to it)
  const double kGain = std::min(1e6, knobFrom("PJ_HIT_GAIN", kOld ? 0.45 : 0.39, 0.0, false, "a hit gain"));
  lo_ = kOrchestraHit.lo;
  hi_ = kOrchestraHit.hi;
  static_assert(std::size(kSections) <= size_t(HitTracker::kMaxSec) && std::size(kOldSections) <= size_t(HitTracker::kMaxSec),
                "HitTracker::kMaxSec (ensemble.h) must count every section of the hit");
  hitTrack_.reset(new HitTracker());
  for (int sec = 0; sec < HitTracker::kMaxSec; ++sec)
    for (int p = 0; p < 128; ++p) hitTrack_->lastRun[sec][p] = -1e9;
  const SectionDef* defs = kOld ? kOldSections : kSections;
  const size_t nDefs = kOld ? std::size(kOldSections) : std::size(kSections);
  const std::string only = [] {
    const char* e = std::getenv("PJ_HIT_ONLY");
    return e ? std::string(e) : std::string();
  }();  // (listening to one section: its instrument's name; empty or unset: whole hit)
  auto addSection = [&](const SectionDef& d) {
    const Instrument* in = findInstrument(d.inst);
    if (!in || std::strcmp(in->name, "orchestra-hit") == 0) {
      std::fprintf(stderr, "orchestra hit: invalid or self-referential instrument %s (its sections' table, orchhit.cc)\n", d.inst);
      std::abort();  // (a name changed elsewhere: a hit without that section would sound, and pass)
    }
    Section s;
    const bool isStr = isStringSection(*in);
    if (isStr) {
      // (the string section, the hit's own: not a client of a played file's string orchestra; RAII-guarded)
      ScopedShareStrings noShare(false);
      s.ens.reset(new Ensemble(*in, Calibration(), 1, false, room));
    } else {
      kidCals_.push_back(std::make_unique<Calibration>(knob("PJ_NOCAL", 0) > 0 ? Calibration() : calibrate(*in, 440, nullptr)));
      s.ens.reset(new Ensemble(std::vector<Member>(d.players, Member{in, kidCals_.back().get()}), false, room));
    }
    s.ens->quiet_ = true;
    for (Slot& f : s.ens->f_)  // (the hit's cello and bass: their octaves as before, no double stops)
      if (auto* bp = dynamic_cast<BowPlayer*>(&f.v->player())) bp->setDoubleStops(0);
    s.offs.assign(d.offs, d.offs + d.nOffs);
    s.lo = d.lo;
    s.hi = d.hi;
    s.gain = float(d.gain * kGain);
    s.stops = d.stops;
    s.strings = isStr;
    s.lead = noteLead(*in) + d.ahead;
    s.run = d.run;
    s.roll = d.roll;
    s.fixedKey = d.fixedKey;
    if (std::strcmp(d.inst, "concert-bass-drum") == 0) s.ens->asBuilt_ = true;
    kids_.push_back(std::move(s));
  };
  for (const SectionDef& d : std::vector<SectionDef>(defs, defs + nDefs))
    if (only.empty() || ("," + only + ",").find(std::string(",") + d.inst + ",") != std::string::npos) addSection(d);  // (one, or several: piccolo,flute)
  if (!only.empty() && !kids_.empty()) std::fprintf(stderr, "PJ_HIT_ONLY=%s: %zu of the hit's %zu sections\n", only.c_str(), kids_.size(), nDefs);
  // (PJ_HIT_ONLY naming no section left the orchestra with neither sections nor voices: the next key
  // fell through Ensemble::keyOn's dispatches onto f_[0] of the empty pool and crashed there. Say so
  // and play the whole hit, as without PJ_HIT_ONLY.)
  if (!only.empty() && kids_.empty()) {
    std::string have;
    for (const SectionDef& d : std::vector<SectionDef>(defs, defs + nDefs))
      if (have.find(d.inst) == std::string::npos) {
        if (!have.empty()) have += ", ";
        have += d.inst;
      }
    std::fprintf(stderr, "PJ_HIT_ONLY=%s is no section of the hit (%s): playing the whole hit\n", only.c_str(), have.c_str());
    for (const SectionDef& d : std::vector<SectionDef>(defs, defs + nDefs)) addSection(d);
  }
}

// A key outside the hit's compass (C1..C7): moved by octaves into it, the chord on its own root as the
// file's key names it (a B0 hit is the B1 chord, not the C1's); PJ_HIT_FOLD 0: played at the edge key,
// as before 2026-12-05.
bool Ensemble::hitFolds() {
  static const bool kFold = knob("PJ_HIT_FOLD", knob("PJ_HIT_OLD", 0) > 0 ? 0 : 1) > 0;  // (the old hit: at the edge key)
  return kFold;
}

int Ensemble::hitKey(int key) const {
  if (!hitFolds()) return std::clamp(key, lo_, hi_);
  long long k = key;
  if (k < lo_) k += ((lo_ - k + 11) / 12) * 12;
  else if (k > hi_) k -= ((k - hi_ + 11) / 12) * 12;
  return std::clamp(int(k), lo_, hi_);
}

// A pitch let go by one hit: it ends unless another hit still holds it: hitTrack_->held counts, a pitch of a section, the
// hits whose stroke is due or played and not followed by its own let-go (a grace note's), or who share another's; one whose
// sections were stopped (PJ_HIT_LEN) holds none of theirs.
void Ensemble::hitLetGo(const Hit& /*h*/, int section, int pitch) {
  if (hitTrack_ && section >= 0 && section < HitTracker::kMaxSec && pitch >= 0 && pitch < 128) {
    if (hitTrack_->held[section][pitch] > 0) return;
  }
  kids_[size_t(section)].ens->noteOff(pitch);
}

// A key: the tutti's notes per section, as timed events. The run-ups (the page's grace notes into
// the chord: piccolo and first flute slur up a quick figure to their note, the piano rolls its chord
// from the bottom) take kLead seconds. Played from a file the key comes that much early (noteLead)
// and the tutti lands on the beat; live the tutti sounds at once and the runs arrive kLead later.
void Ensemble::hitOn(int key, int velocity) {
  static const double kLead = noteLead(kOrchestraHit);  // (PJ_HIT_LEAD: the file player brings the key that much early)
  if (key < lo_ || key > hi_) compassNote(hitFolds() ? Compass::kFolded : Compass::kClamped, key, lo_, hi_);
  // Keep hits_ strictly bounded on out-of-range programmatic keys by normalizing outside 0..127.
  const int storeKey = (key >= 0 && key <= 127) ? key : hitKey(key);
  if (chordOn(key, velocity)) return;
  hitLingerEnd();
  hitOff(storeKey, true, true);
  Hit h;
  h.vel = velocity;
  h.apart = now_ - lastHitAt_;
  if (h.apart < 0.035 && !hits_.empty()) h.apart = hits_.back().apart;  // (one chord of hits)
  else lastHitAt_ = now_;
  // (a decoration under way gives way to the new hit: what sounds of it is still let go)
  for (Hit& o : hits_)
    for (size_t e = o.next; e < o.ev.size(); ++e)
      if (o.ev[e].turn && o.ev[e].on) o.ev[e].section = -1;
  h.key = storeKey;  // (the key as played: two 0..127 keys that fold onto one pitch are two hits, pitches shared below)
  const int foldedKey = hitKey(key);
  h.tuttiAt = now_ + (noteLeadsApplied() ? kLead : 0);
  const double runEnd = now_ + kLead;
  h.runEnd = runEnd;
  HitTracker* const tr = hitTrack_.get();
  for (Section& s : kids_) {
    const int k = int(&s - kids_.data());
    std::vector<int> notes;
    if (s.fixedKey >= 0) notes.push_back(s.fixedKey);
    else for (int o : s.offs) {
      int p = foldedKey + o;
      while (p > s.hi) p -= 12;
      while (p < s.lo) p += 12;
      if (p > s.hi) continue;  // (a range under an octave: nothing fits)
      if (std::find(notes.begin(), notes.end(), p) == notes.end()) notes.push_back(p);
    }
    // (the strings are one block with one compass, so at its ends a whole section could have no note in its own reach: the
    // violins none under G1, the double basses none over E6. The key's own pitch class, then, where that section has it
    // nearest: the violins from their G up, the basses under E3)
    static const bool kAllStrings = knob("PJ_HIT_ALL_STRINGS", 1) > 0;  // (0: as before 2026-12-20)
    if (kAllStrings && s.strings) {
      if (std::none_of(notes.begin(), notes.end(), [](int p) { return p >= 55; })) notes.push_back(55 + (foldedKey + 5) % 12);
      if (std::none_of(notes.begin(), notes.end(), [](int p) { return p <= 52; })) notes.push_back(41 + (foldedKey + 7) % 12);
    }
    // (PJ_HIT_RESTRIKE=0: a wind's, brass's or string's note that another hit holds is shared however long ago it was struck,
    // as before 2026-12-23: a hit an octave from a held one came without most of its winds and brass)
    static const bool kRestrike = knob("PJ_HIT_RESTRIKE", 1) > 0;
    // (a note another held hit already plays in this section, struck with this one, is shared: O(1) lookup via hitTrack_->held/lastRun)
    if (tr && k < HitTracker::kMaxSec) {
      for (size_t i = notes.size(); i-- > 0;) {
        const int p = notes[i];
        if (p >= 0 && p < 128 && tr->held[k][p] > 0 && ((s.stops && !kRestrike) || now_ + kLead - tr->lastRun[k][p] < 0.05)) {
          h.shares.push_back({k, p});
          h.holding.push_back({k, p});
          ++tr->held[k][p];
          ++tr->shared[k][p];
          notes.erase(notes.begin() + long(i));
        }
      }
    }
    if (notes.empty()) continue;
    if (s.run) {
      // Three grace notes up to the note, slurred (each key down before the last is let go).
      static const int kSteps[3] = {-7, -5, -2};
      int prev = -1;
      for (int i = 0; i <= 3; ++i) {
        const int p = i < 3 ? notes[0] + kSteps[i] : notes[0];
        const double t = now_ + (runEnd - now_) * i / 3;
        if (p < s.lo - 7) continue;
        h.ev.push_back({t, k, p, i < 3 ? std::max(1, velocity - 25) : velocity, true});
        if (prev >= 0) h.ev.push_back({t + 0.012, k, prev, 0, false});
        prev = p;
      }
      if (tr && k < HitTracker::kMaxSec && notes[0] >= 0 && notes[0] < 128) {
        h.holding.push_back({k, notes[0]});
        ++tr->held[k][notes[0]];
        tr->lastRun[k][notes[0]] = std::max(tr->lastRun[k][notes[0]], runEnd);
      }
    } else if (s.roll) {
      std::sort(notes.begin(), notes.end());
      for (size_t i = 0; i < notes.size(); ++i) {
        const int p = notes[i];
        const double evT = notes.size() == 1 ? std::max(now_, h.tuttiAt - s.lead)
                                             : now_ + (runEnd - now_) * double(i) / double(notes.size() - 1);
        h.ev.push_back({evT, k, p, velocity, true});
        if (tr && k < HitTracker::kMaxSec && p >= 0 && p < 128) {
          h.holding.push_back({k, p});
          ++tr->held[k][p];
          tr->lastRun[k][p] = std::max(tr->lastRun[k][p], runEnd);
        }
      }
    } else {
      // (a section that acts late on its keys, the cello for its pizzicato, is given them early)
      for (int p : notes) {
        h.ev.push_back({std::max(now_, h.tuttiAt - s.lead), k, p, velocity, true});
        if (tr && k < HitTracker::kMaxSec && p >= 0 && p < 128) {
          h.holding.push_back({k, p});
          ++tr->held[k][p];
          tr->lastRun[k][p] = std::max(tr->lastRun[k][p], runEnd);
        }
      }
    }
  }
  std::stable_sort(h.ev.begin(), h.ev.end(), [](const HitEvent& a, const HitEvent& b) { return a.t < b.t; });
  hits_.push_back(std::move(h));
}

// The decoration: a held hit's chord has landed, and one player on top of it plays a turn, slurred: the note above, the
// note, the note below, the note. The piccolo in a hit from Bb3 up; in a lower one a lower instrument, in the register
// where it carries: the first flute, an oboe, a clarinet, in the lowest a horn. Only over a hit that stands by itself (the
// top key of a chord of hits, none within kApart before it), or quick stabs would all be decorated alike. The note
// below is the leading note, or a whole tone below where another held hit has the minor seventh; the note above a whole
// tone, or a semitone where one has the minor second.
void Ensemble::hitTurn(Hit& h) {
  static const double kStep = std::max(0.03, knob("PJ_HIT_TURN_STEP", 0.11));  // (s, a note; the horn a quarter longer)
  static constexpr double kApart = 0.8;
  struct Who { int from; const char* inst; double step; };
  static const Who kWho[] = {{58, "piccolo", 1}, {52, "flute", 1}, {44, "oboe", 1}, {34, "clarinet", 1}, {0, "horn", 1.25}};
  HitTracker* const tr = hitTrack_.get();
  if (!tr) return;
  const int key = hitKey(h.key);
  int below = 1, above = 2;
  for (const Hit& o : hits_) {
    if (&o == &h) continue;
    const int ok = hitKey(o.key);
    if (o.tuttiAt > h.tuttiAt - 0.06 && (o.tuttiAt > h.tuttiAt + 0.06 || ok >= key)) return;
    const int pc = ((ok - key) % 12 + 12) % 12;
    if (pc == 10) below = 2;
    if (pc == 1) above = 1;
  }
  if (h.apart < kApart) return;
  const Who* w = kWho;
  while (key < w->from) ++w;
  for (Section& s : kids_) {
    const int k = int(&s - kids_.data());
    if (k >= HitTracker::kMaxSec || std::strcmp(s.ens->f_.empty() ? "" : s.ens->f_[0].v->instrument().name, w->inst) != 0) continue;
    int p = -1;  // (the section's top note, if this hit alone holds it)
    for (const auto& sp : h.holding)
      if (sp.first == k) p = std::max(p, sp.second);
    if (p < 0 || tr->held[k][p] != 1) return;
    const int vel = std::max(1, h.vel - 6);
    const auto turn = [&](int sec, int top, double late) {
      const int line[5] = {top, top + above, top, top - below, top};
      for (int i = 1; i < 5; ++i) {
        const double t = now_ + late + (i - 1) * kStep * w->step;
        h.ev.push_back({t, sec, line[i], vel, true, true, i == 4});
        h.ev.push_back({t + 0.012, sec, line[i - 1], 0, false, true});
      }
    };
    turn(k, p, 0);
    // (the piccolo's doubled by the flute that holds the octave under it, a hair after; the owner, 2026-12-26: "normal
    // flute can double the decorating the piccolo flute does". PJ_HIT_TURN_FLUTE=0: the piccolo alone)
    static const bool kDouble = knob("PJ_HIT_TURN_FLUTE", 1) > 0;
    if (kDouble && w == kWho && p >= 12)
      for (const auto& sp : h.holding) {
        const int f = sp.first;
        if (f < 0 || f >= HitTracker::kMaxSec || f >= int(kids_.size()) || sp.second != p - 12 || tr->held[f][p - 12] != 1) continue;
        const Ensemble& e = *kids_[size_t(f)].ens;
        if (e.f_.empty() || std::strcmp(e.f_[0].v->instrument().name, "flute") != 0) continue;
        turn(f, p - 12, 0.005);
        break;
      }
    std::stable_sort(h.ev.begin() + long(h.next), h.ev.end(), [](const HitEvent& a, const HitEvent& b) { return a.t < b.t; });
    return;
  }
}

// The key let go: the hit ends, but not before the tutti has sounded kMin seconds (a file's very
// short note is still a hit) and the runs' last notes, live kLead after it, half of that. force: at once (the key struck
// again).
void Ensemble::hitOff(int key, bool all, bool force) {
  static const double kMin = knobFrom("PJ_HIT_MIN", 0.10, 0.0, false, "a minimum hit duration (s)");
  int storeKey = (key >= 0 && key <= 127) ? key : hitKey(key);
  if (!force && all && lingerAt_ == now_)
    for (Hit& h : hits_)
      if (h.offAt < 0 && (h.chord ? std::find(h.keys.begin(), h.keys.end(), storeKey) != h.keys.end() : h.key == storeKey)) {
        h.linger = true;
        return;
      }
  if (!force)  // (a chord: its orchestra plays until its last key is up)
    for (Hit& h : hits_) {
      const auto at = std::find(h.keys.begin(), h.keys.end(), storeKey);
      if (!h.chord || at == h.keys.end()) continue;
      h.keys.erase(at);
      if (!h.keys.empty()) return;
      storeKey = h.key;
      break;
    }
  HitTracker* const tr = hitTrack_.get();
  for (size_t i = 0; i < hits_.size(); ++i) {
    Hit& h = hits_[i];
    if (h.key != storeKey) continue;
    const double least = std::max(h.tuttiAt + kMin, h.runEnd + 0.5 * kMin);
    if (all && !force && now_ < least) { h.offAt = least; continue; }
    // Decrement held counts for the entries this hit is releasing BEFORE calling hitLetGo so O(1) held==0 check is exact.
    if (tr) {
      for (const auto& sp : h.holding) {
        if (sp.first < 0 || sp.first >= HitTracker::kMaxSec || sp.second < 0 || sp.second >= 128) continue;
        const bool alreadyStopped = h.stopped && kids_[size_t(sp.first)].stops;
        const bool releaseThis = all ? !alreadyStopped : (!h.stopped && kids_[size_t(sp.first)].stops);
        if (releaseThis && tr->held[sp.first][sp.second] > 0) --tr->held[sp.first][sp.second];
      }
      if (all) {
        for (const auto& sp : h.shares)
          if (sp.first >= 0 && sp.first < HitTracker::kMaxSec && sp.second >= 0 && sp.second < 128 && tr->shared[sp.first][sp.second] > 0)
            --tr->shared[sp.first][sp.second];
      }
    }
    for (size_t e = 0; e < h.next; ++e) {
      const HitEvent& ev = h.ev[e];
      if (ev.section < 0 || !ev.on || (!all && !kids_[ev.section].stops)) continue;
      hitLetGo(h, ev.section, ev.pitch);
    }
    for (const auto& s : h.shares)
      if (all || kids_[size_t(s.first)].stops) hitLetGo(h, s.first, s.second);
    if (all) {
      // (a stroke not yet played that a later hit counts on: that one's now; skipped in O(1) when shared==0)
      for (size_t e = h.next; e < h.ev.size(); ++e) {
        const HitEvent& ev = h.ev[e];
        if (!ev.on || ev.section < 0 || ev.section >= HitTracker::kMaxSec || ev.pitch < 0 || ev.pitch >= 128) continue;
        if (tr) tr->lastRun[ev.section][ev.pitch] = -1e9;  // (never played: the next hit is not to take it for struck)
        if (tr && tr->shared[ev.section][ev.pitch] == 0) continue;
        // (a grace note, its own let-go still to come: not the stroke another hit holds on to)
        if (std::any_of(h.ev.begin() + long(e) + 1, h.ev.end(), [&](const HitEvent& o) { return !o.on && o.section == ev.section && o.pitch == ev.pitch; })) continue;
        const std::pair<int, int> sp(ev.section, ev.pitch);
        for (Hit& to : hits_) {
          if (&to == &h) continue;
          const auto at = std::find(to.shares.begin(), to.shares.end(), sp);
          if (at == to.shares.end()) continue;
          to.shares.erase(at);
          if (tr && tr->shared[ev.section][ev.pitch] > 0) --tr->shared[ev.section][ev.pitch];
          to.ev.insert(std::upper_bound(to.ev.begin() + long(to.next), to.ev.end(), ev,
                                        [](const HitEvent& a, const HitEvent& b) { return a.t < b.t; }),
                       ev);
          break;
        }
      }
      hits_.erase(hits_.begin() + i);
      --i;
    } else {
      // (the sections that stop play nothing more of this hit)
      for (size_t e = h.next; e < h.ev.size(); ++e)
        if (h.ev[e].section >= 0 && kids_[h.ev[e].section].stops) h.ev[e].section = -1;
    }
  }
}

// No chord took over what waited for one: it is let go as its key was.
void Ensemble::hitLingerEnd() {
  if (lingerAt_ < 0) return;
  lingerAt_ = -1;
  for (size_t i = 0; i < hits_.size();) {
    if (!hits_[i].linger) { ++i; continue; }
    hits_[i].linger = false;
    hits_[i].keys.clear();
    if (hits_[i].offAt >= 0) { ++i; continue; }
    const size_t had = hits_.size();
    hitOff(hits_[i].key, true, false);
    if (hits_.size() == had) ++i;
  }
}

void Ensemble::hitRender(float* left, float* right, int n) {
  if (n <= 0) return;
  hitLingerEnd();
  const double kLen = knobFrom("PJ_HIT_LEN", 0, 0.0, false, "a hit length (s)");  // (> 0: the players stop this long after the tutti or the run-ups' end, the later, a held key or not)
  const double kBody = knob("PJ_HIT_OLD", 0) > 0 ? 1.0 : knobFrom("PJ_HIT_BODY", 0.75, 0.0, false, "a hit body scale");
  std::fill(left, left + n, 0.0f);
  std::fill(right, right + n, 0.0f);
  float hitL[128], hitR[128];
  // (PJ_HIT_TURN: so long after the landing the decoration starts, s; 0: none, as before 2026-12-25)
  static const double kTurn = knobFrom("PJ_HIT_TURN", knob("PJ_HIT_OLD", 0) > 0 ? 0 : 0.15, 0.0, false, "a time (s)");
  for (int done = 0; done < n;) {
    const double due = now_ + 0.5 / 48000;
    if (centsAt_ >= 0 && due >= centsAt_) centsAt_ = -1, chordTune(chordWas_.cents);
    for (size_t i = 0; i < hits_.size(); ++i) {
      Hit& h = hits_[i];
      if (kTurn > 0 && !h.turned && !h.stopped && h.offAt < 0 && due >= std::max(h.tuttiAt, h.runEnd) + kTurn) {
        h.turned = true;
        hitTurn(h);
      }
      for (; h.next < h.ev.size() && h.ev[h.next].t <= due; ++h.next) {
        const HitEvent& e = h.ev[h.next];
        if (e.section < 0) continue;
        if (e.on && kBody < 1 && kids_[e.section].stops && !kids_[e.section].run && e.from < 0 && (!e.turn || e.last)) {  // (a sforzando: bodyNext)
          const double bv = std::clamp(double(e.vel) * kBody, 1.0, 127.0);
          kids_[e.section].ens->bodyNext(int(std::lround(bv)));
        }
        if ((e.turn || e.from >= 0) && e.on) kids_[e.section].ens->slurNext_ = true, kids_[e.section].ens->slurFrom_ = e.from;
        // (a chord's slurred note goes on at the level the one before was held at: its body's)
        const bool slurred = e.on && e.from >= 0 && kids_[e.section].stops && !kids_[e.section].run;
        if (e.on) kids_[e.section].ens->noteOn(e.pitch, slurred ? std::max(1, int(std::lround(e.vel * std::min(1.0, kBody)))) : e.vel);
        else if (e.turn || e.force) kids_[e.section].ens->noteOff(e.pitch);  // (the hit still counts its own note as held: it comes back to it)
        else hitLetGo(h, e.section, e.pitch);
      }
      if (kLen > 0 && !h.stopped && due - std::max(h.tuttiAt, h.runEnd) >= kLen) { hitOff(h.key, false, true); h.stopped = true; }
      if (h.offAt >= 0 && due >= h.offAt) { hitOff(h.key, true, true); --i; }
    }
    const int m = std::min(n - done, 128);
    for (Section& s : kids_) {
      s.ens->render(hitL, hitR, m);
      for (int i = 0; i < m; ++i) {
        left[done + i] += s.gain * hitL[i];
        right[done + i] += s.gain * hitR[i];
      }
    }
    now_ += m / 48000.0;
    done += m;
  }
}

}  // namespace pajupilli
