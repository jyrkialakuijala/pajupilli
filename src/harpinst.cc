#include "harpinst.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "knob.h"
#include "songclock.h"
#include "vmath.h"

namespace pajupilli {

bool harpInstrument(const Instrument& inst) { return std::strcmp(inst.name, "harp") == 0; }

HarpModel::HarpModel(const Instrument& inst) : Tube(inst), h_(inst.fs) {}

void HarpModel::resetAir() {
  Tube::resetAir();
  h_.reset();
  side_.clear();
  last_ = 0;
}

const float* HarpModel::takeSide(int n) {
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

float HarpModel::sample() {
  last_ = h_.sample();
  // Safety cap only far above any single render block so multi-second blocks (e.g. 48000 samples)
  // are never truncated mid-block; Voice::render drains takeSide(0) each block when unused.
  if (side_.size() > 262144) side_.clear();
  side_.push_back(float(outScale()) * h_.side());
  return finish(last_);
}

HarpPlayer::HarpPlayer(HarpModel& m) : Performer(m), m_(m) {
  std::fill(keyString_, keyString_ + 128, -1);
  std::fill(heldBy_, heldBy_ + Harp::kStrings, -1);
  std::fill(pluckedAt_, pluckedAt_ + Harp::kStrings, -1e9);
  std::fill(pluckedPitch_, pluckedPitch_ + Harp::kStrings, -1);
  rollStep_ = knob("PJ_HARP_ROLL", 1.0);      // (x the rolled chord's step; 0: never rolled)
  harmVel_ = knob("PJ_HARP_HARMVEL", 20.0);   // (a lone key this soft: a harmonic; 0: never)
  rest_ = knob("PJ_HARP_REST", 1.0);          // (x the rest before the hands damp; 0: never)
  verbose_ = knob("PJ_HARP_VERBOSE", 0) > 0;  // (each pluck printed to stderr)
  feet_ = knob("PJ_HARP_FEET", 1) > 0;
  spell_ = feet_ && knob("PJ_HARP_SPELL", 1) > 0;
  foot_ = knob("PJ_HARP_FOOT", 0.25);
  footMin_ = knob("PJ_HARP_FOOTMIN", 0.12);
  footLate_ = knob("PJ_HARP_FOOTLATE", 0.05);
  // (tests: the strings not played damped by paper woven through them, as Le Carrou measured)
  paper_ = knob("PJ_HARP_PAPER", 0) > 0;
  if (paper_)
    for (int s = 0; s < Harp::kStrings; ++s) m.harp().damp(s, 20, 0.5, 0.02);
  // (C major until the song's key is known; PJ_HARP_PEDALS: the harpist's own setting, C to B,
  // each b, n or #, kept whatever the song's key)
  for (int l = 0; l < 7; ++l) m.harp().pedal(l, 0);
  if (const char* p = std::getenv("PJ_HARP_PEDALS"); p && *p) {
    const size_t len = std::strlen(p);
    if (len != 7)
      std::fprintf(stderr, "harp: PJ_HARP_PEDALS=\"%s\" has %zu characters (expected 7 for C..B)\n", p, len);
    for (int l = 0; l < 7 && p[l]; ++l) {
      int pos = 0;
      if (p[l] == 'b') pos = -1;
      else if (p[l] == '#') pos = 1;
      else if (p[l] != 'n')
        std::fprintf(stderr, "harp: PJ_HARP_PEDALS[%d]='%c' invalid (expected b, n, or #); using n\n", l, p[l]);
      m.harp().pedal(l, pos);
      keyed_ = true;
    }
  }
  for (int l = 0; l < 7; ++l) tgt_[l] = keyPos_[l] = m.harp().pedalOf(l);
  const int dbg = int(knob("PJ_HARP_ENERGY", -1));
  if (dbg >= 0 && dbg < Harp::kStrings) energyStr_ = dbg;
  else if (dbg >= Harp::kStrings)
    std::fprintf(stderr, "harp: PJ_HARP_ENERGY=%d out of range [0, %d]; ignored\n", dbg, Harp::kStrings - 1);
  if (verbose_ && keyed_) {
    static const char* const kNames[7] = {"C", "D", "E", "F", "G", "A", "B"};
    std::fprintf(stderr, "  0.000 s  pedals (PJ_HARP_PEDALS):");
    for (int l = 0; l < 7; ++l)
      std::fprintf(stderr, " %s%s", kNames[l], tgt_[l] < 0 ? "b" : tgt_[l] > 0 ? "#" : "n");
    std::fprintf(stderr, "\n");
  }
}

double HarpPlayer::ur() {
  return rng_.unit();
}

void HarpPlayer::noteOn(int midi, int velocity) {
  midi &= 127;
  asked_.push_back({midi, velocity});
  shortKey_[midi] = false;
  note_ = midi;
  lastEvent_ = now_;
}

// (A key's length into the part's running mean: the last ~5 keys.)
void HarpPlayer::keyLength(double len) {
  lenAvg_ = lenN_ == 0 ? len : lenAvg_ + 0.2 * (len - lenAvg_);
  ++lenN_;
}

// A short key is an étouffé where the part's keys are long round it: a key let go at once among
// held ones is the stop asked. A line of short keys (a sequencer's staccato, a quick figure) is
// the notes' own length, as the SoundFonts' harps let it ring (research/gm_compare.md 47: "Staccato
// 78 ms vs 311-400"): it rings on, the rests and the harmony's changes damping it. The first keys
// (nothing to read yet), and live: as asked. PJ_HARP_STOPREAD=0: every short key, as before.
bool HarpPlayer::stopShort() const {
  static const bool kRead = knob("PJ_HARP_STOPREAD", 1) > 0;
  return !kRead || lenN_ < 3 || lenAvg_ >= 0.3;
}

double HarpPlayer::lead() const {
  return noteLeadsApplied() ? noteLead(m_.instrument()) : 0.0;
}

void HarpPlayer::noteOff(int midi) {
  midi &= 127;
  if (const double l = lead(); l > 0) {
    bool asked = false;
    for (const Asked& a : asked_) asked = asked || a.midi == midi;
    if (!asked) { offs_.push_back({now_ + l, midi, keyGen_[midi]}); return; }  // (let go as long after its pluck as written)
  }
  keyUp(midi);
}

void HarpPlayer::keyUp(int midi, std::uint64_t gen) {
  midi &= 127;
  if (gen != 0 && keyGen_[midi] != gen) return;  // (stale delayed release from an earlier strike of this key)
  for (const Asked& a : asked_)
    if (a.midi == midi) { shortKey_[midi] = true; return; }  // (let go before it was played: étouffé if it may be)
  lastEvent_ = now_;
  const int s = keyString_[midi];
  if (s < 0) return;
  keyString_[midi] = -1;
  if (heldBy_[s] == midi) heldBy_[s] = -1;
  const double len = now_ - pluckedAt_[s];
  const bool stop = stopShort();
  keyLength(len);
  // Étouffé: a note let go within 0.1 s of its pluck, in no quick passage: the finger put back on
  // the string (its own pluck's place, 1.5 cm), and lifted again.
  if (!hold_ && glissDir_ == 0 && len < 0.10 && rest_ > 0 && stop) {
    // (not before the string has left the finger)
    const double at = std::max(now_, pluckedAt_[s] + 0.03);
    lifts_.push_back({-at, s});  // (negative: a damping, not a lift)
    lifts_.push_back({at + 0.3, s});
    if (verbose_)
      std::fprintf(stderr, "  %.3f s  etouffe string %d (midi %d, len %.3f s)\n", now_, s, midi, len);
  }
}

void HarpPlayer::setHold(bool h) {
  hold_ = h;
  if (h) {
    for (int s = 0; s < Harp::kStrings; ++s) {
      if (paper_) m_.harp().damp(s, 20, 0.5, 0.02);
      else m_.harp().damp(s, 0);
    }
  }
}

// The feet (2026-12-04, PJ_HARP_FEET; 0: every pedal moves at once, as often as asked, as before).
// A harpist's left foot works the D, C and B pedals, the right E, F, G and A, one pedal at a time:
// a second move of one foot comes PJ_HARP_FOOTMIN (0.12 s) after its last at the soonest (lift,
// slide, press), and the note it is for waits for it, at most PJ_HARP_FOOTLATE (0.05 s; past it the
// foot hurries). A move within PJ_HARP_FOOT (0.25 s) of the foot's last is avoided where another
// spelling serves (choose()). Measured: a chromatic scale in sixteenths at 120 bpm, up 12 -> 6
// pedal moves, down 9 -> 5, one foot twice within 0.2 s 16 -> 0; a chromatic test phrase
// (listen/harp-feet-*.wav) 30 -> 22 moves, one foot again within 0.25 s 8 -> 5.
namespace {
int footOf(int letter) { return letter == 0 || letter == 1 || letter == 6 ? 0 : 1; }  // (C, D, B: left)
}  // namespace

// The pedal of a letter to pos, when its foot can (at or after targetAt; returned: then): its
// strings that ring loud damped first (but `except`, about to be plucked).
double HarpPlayer::setPedal(int letter, int pos, int except, double targetAt) {
  if (tgt_[letter] == pos) {
    for (const PedalMove& pm : pedals_)
      if (pm.letter == letter) return std::max(targetAt, pm.at);  // (on its way there)
    return targetAt;
  }
  tgt_[letter] = pos;
  ++pedalsMoved_;
  double at = targetAt;
  if (feet_) {
    const int f = footOf(letter);
    at = std::max(targetAt, std::min(footAt_[f] + footMin_, targetAt + footLate_));
    footAt_[f] = at;
  }
  const PedalMove pm{at, letter, pos, except};
  if (at <= now_) movePedal(pm);
  else pedals_.push_back(pm);
  return at;
}

void HarpPlayer::movePedal(const PedalMove& pm) {
  Harp& h = m_.harp();
  if (h.pedalOf(pm.letter) == pm.pos) return;
  for (int q = pm.letter; q < Harp::kStrings; q += 7)
    if (q != pm.except && Harp::hasDiscs(q) && h.energy(q) > 3e-6 && !hold_) {
      h.damp(q, 120, 0.42, 0.03);
      lifts_.push_back({now_ + 0.2, q});
    }
  h.pedal(pm.letter, pm.pos);
  if (verbose_) {
    static const char* const kNames[7] = {"C", "D", "E", "F", "G", "A", "B"};
    std::fprintf(stderr, "  %.3f s  pedal %s%s (%s foot)\n", now_, kNames[pm.letter], pm.pos < 0 ? "b" : pm.pos > 0 ? "#" : "n",
                 footOf(pm.letter) == 0 ? "left" : "right");
  }
}

// Palms on the strings below `below` that sound over minEnergy (J).
void HarpPlayer::dampStrings(int below, double rate, double minEnergy, int except) {
  Harp& h = m_.harp();
  int damped = 0;
  for (int s = 0; s < std::min(below, int(Harp::kStrings)); ++s)
    if (s != except && h.energy(s) > minEnergy && !h.fingerOn(s)) {
      h.damp(s, rate, 0.42, 0.08);
      lifts_.push_back({now_ + 0.4, s});
      ++damped;
    }
  if (verbose_ && damped > 0)
    std::fprintf(stderr, "  %.3f s  damp %d string(s) below %d\n", now_, damped, below);
}

// The string for a pitch, and its pedal: the one that already gives it, else the one whose pedal
// moving disturbs least.
int HarpPlayer::choose(int midi, const std::vector<int>& taken, int* posOut) {
  Harp& h = m_.harp();
  const SongClock& sc = SongClock::get();
  const int tonic = sc.valid && sc.tonic >= 0 ? ((sc.minor ? sc.tonic + 3 : sc.tonic) % 12 + 12) % 12 : 0;
  const bool flatKey = tonic == 5 || tonic == 10 || tonic == 3 || tonic == 8 || tonic == 1;
  int best = -1, bestPos = 0;
  double bestCost = 1e18;
  for (int s = 0; s < Harp::kStrings; ++s) {
    const int acc = midi - Harp::natural(s);
    if (acc < -1 || acc > 1) continue;
    if (!Harp::hasDiscs(s) && acc != 0) continue;
    if (std::find(taken.begin(), taken.end(), s) != taken.end()) continue;
    const int letter = s % 7;
    double c = 0;
    if (Harp::hasDiscs(s) && tgt_[letter] != acc) {
      c += 10;
      // (its foot moved another pedal just now: a second move so soon is hurried, or late)
      if (feet_ && foot_ > 0) {
        const double since = now_ + lead() - footAt_[footOf(letter)];
        if (since < foot_) c += 40 * (1 - std::max(0.0, since) / foot_);
      }
      for (int q = letter; q < Harp::kStrings; q += 7) {
        if (q == s || !Harp::hasDiscs(q)) continue;
        // (it would bend a string that rings; with the feet, one that was played and still sounds
        // within 20 dB of a mezzo-forte pluck: not one ringing along with the others, 30-35 dB
        // under it, which made every spelling as dear)
        if (spell_ ? h.energy(q) > 3e-5 && now_ - pluckedAt_[q] < 10 : h.energy(q) > 1e-6) c += 20;
        if (heldBy_[q] >= 0) c += 50;          // (... or change a held note)
        if (std::find(taken.begin(), taken.end(), q) != taken.end()) c += 1000;  // (... or one of this chord's)
        if (std::any_of(due_.begin(), due_.end(), [q](const Due& d) { return d.string == q; })) c += 1000;  // (... or an unplucked queued note)
      }
      if (pedalsMoved_ >= 2) c += 30;          // (two feet)
      // (its letter just sounded as it is: keep it so; but a pedal going back to the key's position,
      // or a chromatic step spelled the way it goes (up: the letter just played raised, down:
      // lowered), is the harpist's own choice, and leaving the key's position costs a little: with
      // the feet, 2026-12-04)
      const bool back = spell_ && acc == keyPos_[letter], along = spell_ && lineDir_ != 0 && acc == lineDir_;
      if (now_ - letterAt_[letter] < 2.0 && !back && !along) c += 8;
      if (spell_ && !back) c += 4;
      if (spell_ && lineDir_ != 0 && acc == -lineDir_) c += 3;  // (against it: the next step's letter bent back)
    }
    // (a held key's string; not the line's note before, overlapping it: a chromatic step on the
    // string just played is how a harpist plays it, its pedal moved under the finger)
    if (heldBy_[s] >= 0 && !(spell_ && lineDir_ != 0 && heldBy_[s] == midi - lineDir_)) c += 15;
    // (a twin string free: the repeats alternate; with the feet, only for the same pitch again)
    if (now_ - pluckedAt_[s] < 0.3 && h.energy(s) > 1e-6 && (!spell_ || pluckedPitch_[s] == midi)) c += 6;
    if (acc != 0) c += 0.5;
    if ((acc == 1 && flatKey) || (acc == -1 && !flatKey)) c += 0.3;
    if (c < bestCost) {
      bestCost = c;
      best = s;
      bestPos = acc;
    }
  }
  *posOut = bestPos;
  return best;
}

void HarpPlayer::play() {
  Harp& h = m_.harp();
  const SongClock& sc = SongClock::get();
  if (!keyed_) {
    // The pedals set for the song's key before the first note (the harp silent: nothing bends).
    // Exact diatonic 7-pedal signatures for all 12 major keys (C..B); tonic 6 = F# major (6 sharps,
    // E# and F# distinct, no duplicate F natural).
    keyed_ = true;
    if (sc.valid && sc.tonic >= 0) {
      const int tonic = ((sc.minor ? sc.tonic + 3 : sc.tonic) % 12 + 12) % 12;
      static const int kKeySig[12][7] = {
          { 0,  0,  0,  0,  0,  0,  0},  // 0: C  (0)
          { 0, -1, -1,  0, -1, -1, -1},  // 1: Db (5b: B E A D G)
          { 1,  0,  0,  1,  0,  0,  0},  // 2: D  (2#: F C)
          { 0,  0, -1,  0,  0, -1, -1},  // 3: Eb (3b: B E A)
          { 1,  1,  0,  1,  1,  0,  0},  // 4: E  (4#: F C G D)
          { 0,  0,  0,  0,  0,  0, -1},  // 5: F  (1b: B)
          { 1,  1,  1,  1,  1,  1,  0},  // 6: F# (6#: F C G D A E)
          { 0,  0,  0,  1,  0,  0,  0},  // 7: G  (1#: F)
          { 0, -1, -1,  0,  0, -1, -1},  // 8: Ab (4b: B E A D)
          { 1,  0,  0,  1,  1,  0,  0},  // 9: A  (3#: F C G)
          { 0,  0, -1,  0,  0,  0, -1},  // 10: Bb (2b: B E)
          { 1,  1,  0,  1,  1,  1,  0},  // 11: B  (5#: F C G D A)
      };
      for (int l = 0; l < 7; ++l) {
        const int pos = kKeySig[tonic][l];
        h.pedal(l, pos);
        tgt_[l] = keyPos_[l] = pos;
      }
      if (verbose_) {
        static const char* const kNames[7] = {"C", "D", "E", "F", "G", "A", "B"};
        std::fprintf(stderr, "  %.3f s  pedals (key signature):", now_);
        for (int l = 0; l < 7; ++l)
          std::fprintf(stderr, " %s%s", kNames[l], tgt_[l] < 0 ? "b" : tgt_[l] > 0 ? "#" : "n");
        std::fprintf(stderr, "\n");
      }
    }
  }
  std::sort(asked_.begin(), asked_.end(), [](const Asked& a, const Asked& b) { return a.midi < b.midi; });
  const double gap = now_ - lastGesture_;
  // (a single note a semitone from the single note before, within a second: a chromatic line's way)
  lineDir_ = 0;
  if (asked_.size() == 1 && now_ - lastSingleAt_ < 1.0 && std::abs(asked_[0].midi - lastSingle_) == 1)
    lineDir_ = asked_[0].midi - lastSingle_;
  if (asked_.size() == 1) {
    lastSingle_ = asked_[0].midi;
    lastSingleAt_ = now_;
  }
  pedalsMoved_ = 0;
  restDamped_ = endDamped_ = false;
  struct Note { int midi, vel, string, pos; bool harm, shortK; double ready; };
  std::vector<Note> notes;
  std::vector<int> taken;
  int oldTgt[7];
  std::copy(tgt_, tgt_ + 7, oldTgt);
  int vsum = 0;
  for (const Asked& a : asked_) {
    int midi = a.midi;
    if (midi < 24) midi = 24 + ((midi - 24) % 12 + 12) % 12;
    if (midi > 103) midi = 103 - ((103 - midi) % 12 + 12) % 12;
    // A lone soft note in the harmonics' range: the octave harmonic of the string below.
    // (and soft for the part: at most half its recent touch once four notes are read; a file's part
    // waits for them, live it is as asked. A pianissimo piece is not all harmonics. PJ_HARP_HARMREAD=0:
    // as before 2026-12-03)
    static const bool kHarmRead = knob("PJ_HARP_HARMREAD", 1) > 0;
    const bool standsOut = !kHarmRead || (velN_ >= 4 ? a.velocity <= 0.5 * velAvg_ : !cued_);
    const bool harm = harmVel_ > 0 && asked_.size() <= 2 && a.velocity <= harmVel_ && midi >= 52 && midi <= 93 && gap > 0.12 && standsOut;
    int pos = 0;
    const int s = choose(harm ? midi - 12 : midi, taken, &pos);
    if (s < 0) {
      if (verbose_) std::fprintf(stderr, "  %.3f s  drop midi %d (no string available)\n", now_, a.midi);
      continue;
    }
    if (Harp::hasDiscs(s) && tgt_[s % 7] != pos) {
      tgt_[s % 7] = pos;
      ++pedalsMoved_;
    }
    taken.push_back(s);
    notes.push_back({a.midi, a.velocity, s, pos, harm, shortKey_[a.midi & 127], now_});
    vsum += a.velocity;
  }
  asked_.clear();
  if (notes.empty()) {
    std::copy(oldTgt, oldTgt + 7, tgt_);
    return;
  }
  for (const Note& q : notes) {
    velAvg_ = velN_ == 0 ? q.vel : velAvg_ + 0.15 * (q.vel - velAvg_);
    ++velN_;
  }
  const int n = int(notes.size());
  // Rolled (three or more notes, not in a quick succession of chords) or together.
  const double vmean = double(vsum) / n;
  const bool rolled = n >= 3 && rollStep_ > 0 && gap > 0.25;
  const double step = rollStep_ * (0.030 - 0.012 * vmean / 127);
  // (-play: the keys came early by the lead; a lone note or a chord together sounds on the written time, a rolled one
  // begins up to PJ_HARP_ROLLAHEAD (0.5) of its span before it, at most the lead: the middle string on the beat, the
  // top no longer 90-150 ms behind the band. 2026-12-05)
  static const double kRollAhead = knob("PJ_HARP_ROLLAHEAD", 0.5);
  const double l = lead(), base = rolled ? l - std::min(l, kRollAhead * step * (n - 1)) : l;
  // Schedule pedal moves for the actual pluck time (now_ + base) rather than now_, so in -play
  // (where keys arrive `lead` seconds early) ringing strings are not damped/bent 60 ms ahead of the beat.
  std::copy(oldTgt, oldTgt + 7, tgt_);
  pedalsMoved_ = 0;
  for (Note& q : notes)
    q.ready = Harp::hasDiscs(q.string) ? setPedal(q.string % 7, q.pos, q.string, now_ + base) : now_ + base;
  // The glissando: single notes under 60 ms apart, 1-4 semitones on in one direction.
  int fillFrom = -1;
  double fillGap = 0;
  if (n == 1 && !notes[0].harm) {
    const Recent r{now_, notes[0].midi, notes[0].string};
    if (glissDir_ != 0) {
      const Recent& p = recent_.back();
      const int d = r.midi - p.midi;
      if (r.t - p.t < 0.08 && d * glissDir_ > 0 && std::abs(d) <= 5) {
        fillFrom = p.string;
        fillGap = r.t - p.t;
      } else {
        glissDir_ = 0;
      }
    }
    recent_.push_back(r);
    if (recent_.size() > 4) recent_.erase(recent_.begin());
    if (glissDir_ == 0 && recent_.size() >= 3) {
      const Recent &a = recent_[recent_.size() - 3], &b = recent_[recent_.size() - 2], &c = recent_.back();
      const int d1 = b.midi - a.midi, d2 = c.midi - b.midi;
      if (c.t - b.t < 0.06 && b.t - a.t < 0.06 && d1 * d2 > 0 && std::abs(d1) <= 4 && std::abs(d2) <= 4) {
        glissDir_ = d2 > 0 ? 1 : -1;
        fillFrom = b.string;  // (the finger already sliding from the note before)
        fillGap = c.t - b.t;
        std::fill(glissPc_, glissPc_ + 12, false);
        for (const Recent* q : {&a, &b, &c}) glissPc_[((q->midi % 12) + 12) % 12] = true;
        if (verbose_) std::fprintf(stderr, "  %.3f s  (glissando %s)\n", now_, glissDir_ > 0 ? "up" : "down");
      }
    }
    if (glissDir_ != 0) glissPc_[((notes[0].midi % 12) + 12) % 12] = true;
  } else {
    glissDir_ = 0;
    recent_.clear();
  }
  // The hands: the left the bass (below C4), the right the treble, four notes each at most.
  std::sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.string < b.string; });
  int split = 0;
  while (split < n && notes[split].string < 21) ++split;
  if (split > 4 && n - split < 4) split = std::max(4, n - 4);
  if (n - split > 4 && split < 4) split = std::min(n - 4, 4);
  // The bass moving to a new harmony: the left hand stops the bass strings it played that are
  // not in it (not those whose keys are still held).
  if (split > 0 && !hold_ && rest_ > 0) {
    bool pc[12] = {};
    for (const Note& q : notes) pc[soundsAs(q.string) % 12] = true;
    for (int k = 0; k < 128; ++k)
      if (keyString_[k] >= 0) pc[k % 12] = true;
    for (int s = 0; s < 21; ++s) {
      if (std::find(taken.begin(), taken.end(), s) != taken.end() || heldBy_[s] >= 0 || !leftHand_[s]) continue;
      if (now_ - pluckedAt_[s] > 10 || pc[soundsAs(s) % 12] || h.energy(s) < 3e-7) continue;
      if (base > 0) stops_.push_back({now_ + base, s, pluckedAt_[s]});
      else h.damp(s, 60, 0.42, 0.06);
      lifts_.push_back({now_ + base + 0.25, s});
    }
  }
  const double bright = brightness_;
  auto make = [&](const Note& q, int finger, bool gliss) {
    Harp::Pluck p;
    const double v = std::clamp(q.vel, 1, 127) / 127.0;
    const int s = q.string;
    // (how far: Chadefaux's pulls were measured down to a 17.6 cm string; a shorter one is drawn
    // out less, as much of its length as that one. PJ_HARP_DYN_EDGE, 1: stronger full-hand bass
    // wire pull below C2 (+5 dB at C1 tapering to C2) and velocity-sharpened fingertip release
    // width/off/place so ff gains >= 30% centroid brightness over mp; OrchestraReview Cello #10. 0: old.)
    static const bool kDynEdge = knob("PJ_HARP_DYN_EDGE", 1) > 0;
    static const bool kFfBuzz = knob("PJ_HARP_FF_BUZZ", 1) > 0;
    const double bassPull = kDynEdge && s < 7 ? fastPow(10.0, 5.0 * (7 - s) / 7.0 / 20.0) : 1.0;
    // Treble C6..G7 velocity span & ff finger-slap/disc-buzz edge (PJ_HARP_FF_BUZZ=1, OrchestraReview
    // Low Strings #8/#10): widens top-octave dynamic range from ~13 dB toward >=20 dB (unity at mf v=0.5)
    // and sharpens hard-stroke release (v > 0.72) for clear ff spectral bite; 0 restores prior.
    const double topSpan = kFfBuzz && s >= 33 ? fastPow(1.0 + 0.65 * std::clamp((s - 32.0) / 10.0, 0.0, 1.0), v - 0.5) : 1.0;
    p.depth = 0.0005 * fastPow(18.0, v) * std::min(1.0, h.length(s) / 0.176) * bassPull * topSpan;
    // (the middle of the string, a little higher up in the treble; near the board when asked)
    double at = 0.37 + 0.05 * s / 46.0 + 0.02 * (ur() - 0.5);
    if (kDynEdge) at += 0.03 - 0.11 * fastPow(v, 1.3);
    const double ffEdge = kFfBuzz ? std::clamp((v - 0.72) / 0.28, 0.0, 1.0) : 0.0;
    if (ffEdge > 0) at -= 0.055 * ffEdge * ffEdge;
    if (bright >= 1.6) at = std::clamp(0.12 - 0.05 * (bright - 1.6) / 0.9, 0.06, 0.12);
    else at *= std::clamp(1.25 - 0.25 * bright, 0.85, 1.2);
    p.at = std::clamp(at, 0.06, 0.48);
    const bool thumb = finger == 0;
    p.width = kDynEdge ? (thumb ? 0.030 : 0.026) * fastPow(0.22, fastPow(v, 1.2)) : (thumb ? 0.025 : 0.02);
    if (ffEdge > 0) p.width *= 1.0 - 0.28 * ffEdge * ffEdge;
    static const double kAngle[4] = {0.30, 0.45, 0.40, 0.35};  // (rad off the strings' plane: thumb .. ring finger)
    static const double kAngleX = knob("PJ_HARP_ANGLE", 1.0);  // (x the release's angle off the strings' plane; 0: in it)
    p.angle = kAngleX * (kAngle[std::clamp(finger, 0, 3)] + 0.25 * (ur() - 0.5));
    p.pull = std::clamp(0.8 / h.frequency(s), 0.004, 0.025);
    p.slip = (0.0035 - 0.0015 * v) * (0.8 + 0.4 * ur());
    p.carry = 0.0003 + 0.0012 * v;
    p.off = kDynEdge ? 0.0014 * fastPow(0.18 / 1.4, fastPow(v, 1.1)) : 0.0005;
    if (ffEdge > 0) p.off *= 1.0 - 0.35 * ffEdge * ffEdge;
    if (gliss) {
      // (the finger sliding across: in the plane, hardly stopping, lighter)
      p.depth *= 0.7;
      p.angle = 0.05 + 0.1 * ur();
      p.pull = 0.0025;
      p.slip = 0.0012;
      p.stop = 0.3;
      p.width = 0.015;
      p.carry = 0.0005;
    }
    if (q.harm) {
      // (the thumb in the lower half, the hand's side at the middle; mf and softer)
      p.at = 0.25;
      p.width = 0.025;
      p.angle = 0.3;
      p.harmonic = 0.004;
      // (a harmonic is played mezzo-forte or softer whatever the key's softness, which only marked
      // it: "one at f is hardly louder than one at p")
      p.depth = 0.0005 * fastPow(18.0, 0.45 + 0.3 * v) * std::min(1.0, h.length(s) / 0.176);
    }
    return p;
  };
  // Which finger: in each hand the thumb the highest, the fingers below it.
  std::vector<int> finger(n);
  for (int i = 0; i < split; ++i) finger[i] = std::min(3, split - 1 - i);
  for (int i = split; i < n; ++i) finger[i] = std::min(3, n - 1 - i);
  double delay = base;
  if (fillFrom >= 0) {
    // The strings the run passes over: set to the run's pitches if their pedals are free, and
    // swept on the way.
    const int to = notes[0].string, dir = to > fillFrom ? 1 : -1;
    const int k = std::abs(to - fillFrom) - 1;
    // (at the finger's speed: the run's notes as far apart as they came, the strings between
    // evenly among them, all a step late)
    const double dd = std::min(fillGap / (k + 1), 0.025);
    for (int j = 1; j <= k; ++j) {
      const int q = fillFrom + dir * j;
      if (Harp::hasDiscs(q) && !glissPc_[soundsAs(q) % 12]) {
        bool used = false;
        for (const Recent& r : recent_) used = used || r.string % 7 == q % 7;
        // (a foot not free by the time the finger gets there leaves the string as it is)
        if (feet_ && footAt_[footOf(q % 7)] + footMin_ > now_ + delay) used = true;
        if (!used)
          for (int pos = -1; pos <= 1; ++pos)
            if (glissPc_[(Harp::natural(q) + pos + 120) % 12]) { setPedal(q % 7, pos, q, now_ + delay); break; }
      }
      due_.push_back({now_ + delay, q, make({notes[0].midi, notes[0].vel, q, 0, false, false, now_}, 1, true)});
      pluckedAt_[q] = now_ + delay;
      leftHand_[q] = q < 21;
      delay += dd;
    }
  }
  for (int i = 0; i < n; ++i) {
    const Note& q = notes[i];
    const int s = q.string;
    // (a finger put back on this string, still to come, is for the note before: not this one)
    lifts_.erase(std::remove_if(lifts_.begin(), lifts_.end(), [s](const Lift& l) { return l.at < 0 && l.string == s; }), lifts_.end());
    double at = now_ + delay + (rolled ? step * i : 0.006 * ur());
    if (rolled) at += 0.004 * (ur() - 0.5);
    at = std::max(at, q.ready);  // (its pedal's foot still on the way)
    Harp::Pluck p = make(q, finger[i], glissDir_ != 0);
    due_.push_back({at, s, p});
    // (who holds what: release any previous string this MIDI key held before reassigning, e.g. enharmonic twin)
    const int key = q.midi & 127;
    const int prev = keyString_[key];
    if (prev >= 0 && prev != s && heldBy_[prev] == key) heldBy_[prev] = -1;
    if (heldBy_[s] >= 0 && heldBy_[s] != key) keyString_[heldBy_[s] & 127] = -1;
    heldBy_[s] = key;
    keyString_[key] = s;
    keyGen_[key] = ++nextGen_;
    pluckedAt_[s] = at;
    pluckedPitch_[s] = key;
    letterAt_[s % 7] = now_;
    leftHand_[s] = i < split;
    // A key let go before it was played: étouffé at once after the pluck, if it may be.
    if (q.shortK) {
      keyString_[key] = -1;
      heldBy_[s] = -1;
      const bool stop = stopShort();
      keyLength(0);
      if (!hold_ && glissDir_ == 0 && gap > 0.15 && rest_ > 0 && stop) {
        lifts_.push_back({-(at + p.pull + p.slip + 0.03), s});
        lifts_.push_back({at + 0.35, s});
      }
    }
  }
  lastGesture_ = now_;
}

bool HarpPlayer::struckShape(StruckShape* s) const {
  s->name = m_.instrument().name, s->pieces = Harp::kStrings;
  for (int i = 0; i < Harp::kStrings; ++i) s->size.push_back(float(m_.harp().length(i)));
  return true;
}

void HarpPlayer::struckNow(StruckFrame* f) const {
  const Harp& h = m_.harp();
  if (lean_) f->leans = true, f->lean = float(lean_->angle());
  f->ring.resize(size_t(Harp::kStrings));
  for (int s = 0; s < Harp::kStrings; ++s) f->ring[size_t(s)] = float(std::sqrt(std::max(0.0, h.energy(s))));
  static constexpr int kFeet[7] = {1, 0, 6, 2, 3, 4, 5};  // (the pedals from the left: D C B, E F G A)
  for (int k = 0; k < 7; ++k) f->tune[k] = float(h.pedalOf(kFeet[k]));
}

void HarpPlayer::leanOn(std::vector<HarpLean::Phrase> phrases, std::uint64_t seed) {
  // (a large board: nearly all round under 500 Hz, its highs broadly forwards; at rest as loud ahead as the point it was)
  m_.beamOn(2, 500, 0.7, 2000, 1.6, 0.15, HarpLean::rest(), 48000);
  if (m_.beamBands() <= 0) return;
  m_.keepSide();
  lean_ = std::make_unique<HarpLean>(std::move(phrases), seed);
}

void HarpPlayer::render(float* out, int n) {
  if (lean_) {
    const double at = lean_->step(SongClock::get().now, n / fs_);
    if (std::fabs(at - leanSet_) > 0.0005) {
      leanSet_ = at;
      double down, side, place[3];
      lean_->pose(&down, &side, place);
      m_.setBellPose(down, side, place);
    }
  }
  constexpr int kBlock = 16;
  Harp& h = m_.harp();
  if (!asked_.empty()) play();
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    now_ += m / fs_;
    // (-play: the keys let go and the old bass stopped, at their time after the lead)
    for (size_t j = 0; j < offs_.size();)
      if (offs_[j].at <= now_) {
        const int k = offs_[j].midi;
        const std::uint64_t gen = offs_[j].gen;
        offs_.erase(offs_.begin() + j);
        keyUp(k, gen);
      } else {
        ++j;
      }
    for (size_t j = 0; j < stops_.size();)
      if (stops_[j].at <= now_) {
        const int s = stops_[j].string;
        const bool again = pluckedAt_[s] != stops_[j].plucked;
        stops_.erase(stops_.begin() + j);
        if (!hold_ && !again && heldBy_[s] < 0) h.damp(s, 60, 0.42, 0.06);
      } else {
        ++j;
      }
    // (the pedals whose feet were busy, before the plucks waiting for them)
    for (size_t j = 0; j < pedals_.size();) {
      if (pedals_[j].at <= now_) {
        movePedal(pedals_[j]);
        pedals_.erase(pedals_.begin() + j);
      } else {
        ++j;
      }
    }
    for (size_t j = 0; j < due_.size();) {
      if (due_[j].at <= now_) {
        h.pluck(due_[j].string, due_[j].p);
        struck(due_[j].string, std::min(1.0, due_[j].p.depth / 0.009), 0, leftHand_[due_[j].string] ? 0 : 1);
        if (Harp::hasDiscs(due_[j].string)) lastStr_ = due_[j].string;
        if (verbose_) {
          static const char* const kNames[7] = {"C", "D", "E", "F", "G", "A", "B"};
          const int st = due_[j].string, pos = Harp::hasDiscs(st) ? h.pedalOf(st % 7) : 0;
          std::fprintf(stderr, "  %.3f s  pluck %s%s%d (string %d)%s%s\n", now_, kNames[st % 7], pos < 0 ? "b" : pos > 0 ? "#" : "",
                       st / 7 + 1, st, due_[j].p.harmonic > 0 ? " harmonic" : "", due_[j].p.stop < 1 ? " gliss" : "");
        }
        due_.erase(due_.begin() + j);
      } else {
        ++j;
      }
    }
    // The hands: put on (a negative time: the finger back on a string, étouffé) and lifted.
    for (size_t j = 0; j < lifts_.size();) {
      const Lift& l = lifts_[j];
      if (l.at < 0 && -l.at <= now_) {
        if (!hold_ && !h.fingerOn(l.string)) h.damp(l.string, 80, 0.4, 0.015);
        lifts_.erase(lifts_.begin() + j);
      } else if (l.at >= 0 && l.at <= now_) {
        // (not a hand still needed: a newer damping on it keeps its own lift)
        bool later = false;
        for (const Lift& o : lifts_)
          if (&o != &l && o.string == l.string && std::fabs(o.at) > l.at) later = true;
        if (!later && !h.fingerOn(l.string)) {
          if (paper_) h.damp(l.string, 20, 0.5, 0.02);
          else h.damp(l.string, 0);
        }
        lifts_.erase(lifts_.begin() + j);
      } else {
        ++j;
      }
    }
    // At a rest (no key held, nothing played for a beat) the palms damp the strings below C5;
    // at a general pause, all of them.
    if (!hold_ && rest_ > 0 && due_.empty() && pedals_.empty()) {
      bool held = false;
      for (int s = 0; s < Harp::kStrings; ++s) held = held || heldBy_[s] >= 0;
      const SongClock& sc = SongClock::get();
      const double beat = sc.valid ? std::max(0.35, sc.beatLen) : 0.6;
      if (!held && !restDamped_ && now_ - lastEvent_ > rest_ * beat) {
        restDamped_ = true;
        dampStrings(28, 60, 1e-7);
      }
      if (sc.valid && sc.pause && !endDamped_ && !held && now_ - lastEvent_ > 0.2) {
        endDamped_ = true;
        dampStrings(Harp::kStrings, 60, 1e-9);
      }
    }
    // Pedal glissando via pitch wheel on the most recently plucked ringing string (PJ_HARP_PEDAL_GLISS=1).
    static const bool kPedalGliss = knob("PJ_HARP_PEDAL_GLISS", 1) > 0;
    if (kPedalGliss) {
      if (lastStr_ >= 0 && Harp::hasDiscs(lastStr_)) {
        if (std::fabs(roll_) > 0.25 && h.energy(lastStr_) > 1e-6)
          h.glidePedal(lastStr_, std::clamp(std::round(roll_ * 2.0), -1.0, 1.0));
        else if (std::fabs(roll_) < 0.1)
          h.glidePedal(lastStr_, 0.0);
      }
      h.stepGlides(m / fs_);
    }
    m_.process(out + i, m);
    if (energyStr_ >= 0 && now_ >= energyNext_) {
      std::fprintf(stderr, "  energy %.2f s %.4e J, in the plane %.4e J\n", now_, h.energy(energyStr_), h.energyInPlane(energyStr_));
      while (energyNext_ <= now_) energyNext_ += 0.1;
    }
  }
  blowing_ = !h.asleep() || !due_.empty() || !pedals_.empty() || !offs_.empty() || !stops_.empty();
}

}  // namespace pajupilli
