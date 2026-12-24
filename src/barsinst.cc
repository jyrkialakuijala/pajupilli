#include "barsinst.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>

#include "gmkeys_data.h"
#include "knob.h"
#include "maqam.h"

namespace pajupilli {

bool barInstrument(const Instrument& inst) {
  for (const char* n : {"celesta", "glockenspiel", "marimba", "xylophone", "tubular-bells", "music-box"})
    if (std::strcmp(inst.name, n) == 0) return true;
  return false;
}

std::shared_ptr<const BarDesign> BarsModel::designOf(const Instrument& inst) {
  auto d = barDesignShared(inst.name);
  if (!d) {  // (barInstrument knows a name barDesignFor does not)
    std::fprintf(stderr, "%s: no bar design of that name (src/bars.cc)\n", inst.name);
    std::abort();
  }
  return d;
}

BarsModel::BarsModel(const Instrument& inst) : Tube(inst), bars_(inst.fs, designOf(inst)) {}

void BarsModel::seed(unsigned s) {
  Tube::seed(s);
  bars_.seed(s);
}

void BarsModel::resetAir() {
  Tube::resetAir();
  bars_.reset();
  side_.clear();
  for (auto& p : part_) p.clear();
  last_ = 0;
}

float BarsModel::sample() {
  // (The microphones' pressure, Pa.)
  last_ = bars_.sample();
  side_.push_back(float(outScale()) * bars_.side());
  const float out = finish(last_);
  if (!part_.empty()) {
    if (part_[0].size() >= 1 << 15)  // (nobody takes them: played without a room)
      for (auto& p : part_) p.clear();
    float sum = 0;
    for (size_t j = 0; j + 1 < part_.size(); ++j) {
      const float b = float(outScale()) * bars_.seat(int(j));
      part_[j].push_back(b);
      sum += b;
    }
    part_.back().push_back(out - sum);
  }
  return out;
}

void BarsModel::placeBells(const BellSeats& seats) {
  static_assert(BellSeats::kMax <= Bars::kSeats);
  if (!part_.empty() || seats.n <= 0) return;
  signed char of[Bars::kMaxKeys];
  for (int k = 0; k < bars_.keys(); ++k) of[k] = seats.of[(bars_.lowMidi() + k) & 127];
  bars_.keepSeats(of);
  seats.rest(&partPlace_, &partLobe_);
  part_.resize(partPlace_.size() / 3);
}

const float* BarsModel::takePart(int n, int j) {
  if (part_.empty()) return Tube::takePart(n, j);
  if (j < 0 || j >= int(part_.size())) return nullptr;
  std::vector<float>& p = part_[size_t(j)];
  partOut_.assign(size_t(n), 0.0f);
  const int have = int(p.size()), m = std::min(n, have);
  std::copy(p.end() - m, p.end(), partOut_.end() - m);
  p.clear();
  return partOut_.data();
}

BarsPlayer::BarsPlayer(BarsModel& m) : Performer(m), m_(m) {
  std::fill(std::begin(playedOn_), std::end(playedOn_), -1);
  // (the key rows are read by the bar that sounds, kGmFolds, src/gmkeys_data.h: the compass there is the one built here)
  const Bars& b = m.bars();
  for (const GmFold& f : kGmFolds)
    if (std::strcmp(f.name, b.design().name) == 0 && (f.lo != b.lowMidi() || f.hi != b.lowMidi() + b.keys() - 1))
      std::fprintf(stderr, "%s has bars %d .. %d, and its key row is read as folded into %d .. %d (kGmFolds, src/gmkeys_data.h)\n", f.name, b.lowMidi(),
                   b.lowMidi() + b.keys() - 1, f.lo, f.hi);
}

int BarsPlayer::keyOf(int midi) const {
  const int lo = m_.bars().lowMidi(), hi = lo + m_.bars().keys() - 1;
  // Orchestral tubular bells written in C3..B3 (Berlioz Fantastique chimes, OrchestraReview
  // Percussion #18): in an orchestral piece play on the chime tubes an octave up (C4..B4) rather than the church bell; in
  // every other piece the church bells ring (the owner, 2026-12-24; until then any conducted file had the tubes).
  // (PJ_BELLS_ORCH_OCT: 1 by the piece, setChimes, 2 always tubes, 0 always church bells.)
  static const int kOrchOct = int(knob("PJ_BELLS_ORCH_OCT", 1));
  if (kOrchOct > 0 && std::strcmp(m_.bars().design().name, "tubular-bells") == 0 &&
      midi >= 48 && midi < 60 && (kOrchOct >= 2 || chimes_))
    midi += 12;
  while (midi < lo) midi += 12;
  while (midi > hi) midi -= 12;
  return midi - lo;
}

// The face for a stroke at this velocity: the hard one from PJ_BELLS_HARD_VEL (100) up, the
// soft one below PJ_BELLS_SOFT_VEL (80), between them the one in the hand; turned only after a
// gap of PJ_BELLS_TURN s (0.4). PJ_BELLS_FACE: 0 always the soft, 1 always the hard, -1 (the
// default) by the velocity.
int BarsPlayer::faceFor(int velocity) {
  static const double hardV = knob("PJ_BELLS_HARD_VEL", 100), softV = knob("PJ_BELLS_SOFT_VEL", 80);
  static const double turn = knob("PJ_BELLS_TURN", 0.4);
  static const int fixed = int(knob("PJ_BELLS_FACE", -1));
  if (fixed == 0 || fixed == 1) return fixed;
  const bool time = clock_ - lastStroke_ >= turn;
  if (time && velocity >= hardV) face_ = 1;
  else if (time && velocity < softV) face_ = 0;
  return face_;
}

// The band's pull on a stroke of key (research/tubular_bells.md 9): its own partials (the first
// of each doublet), their levels as the design has them under the soft face, the bells' tierce
// and the tubes' P3 lightly (their colour, not a thing to tune by).
double BarsPlayer::pull(int key, int midi, double* weight) const {
  *weight = 0;
  if (!band_) return 0;
  const BarKey& b = m_.bars().design().key[key];
  double pl[32], pw[32], pk[32];
  int np = 0;
  for (int m = 0; m < b.modes && np < 32; ++m) {
    // (rad and hit are the shapes' values, of either sign: the level is their product's size. Until 2026-12-20 a mode of
    // negative rad, the fundamental of every bar of the celesta and the marimba among them, was left out)
    if (b.rad[m] == 0 || b.hit[m] == 0 || b.ratio[m] * b.f1 > 5000) continue;
    bool second = false;
    for (int j = 0; j < m; ++j) second |= b.pair[j] == m;
    if (second) continue;
    const double r = b.ratio[m], w = 2 * 3.14159265358979 * b.f1 * r;
    const bool colour = (r > 1.15 && r < 1.3);
    pl[np] = std::log2(r);
    // (a doublet heard by its order round a bell: its two directions' sound, PJ_BELLS_ORDERS, either sign)
    const bool ord = b.order[m] > 1 && b.pair[m] > m;
    const double rd = ord ? std::hypot(b.rad[m], b.rad[b.pair[m]]) / std::sqrt(2.0) : std::fabs(b.rad[m]);
    pw[np] = rd * std::fabs(b.hit[m]) * w * (colour ? 0.3 : 1.0);
    pk[np] = std::max(1.0, r);
    ++np;
  }
  BandListener me;
  me.self = self_;
  me.f0 = b.f1;
  me.pl = pl;
  me.pw = pw;
  me.pk = pk;
  me.np = np;
  me.hearOwn = true;  // (its own bells ringing: a melody's notes fit each other too)
  if (const BandNote* own = band_->find(self_, midi)) {
    me.at = own->at;
    me.pitch = own->pitch;
  } else {
    me.at = band_->now();
    me.pitch = midi;
  }
  return bandPull(*band_, me, weight);
}

void BarsPlayer::noteOn(int midi, int velocity) {
  const int key = keyOf(midi);
  const bool tubular = std::strcmp(m_.bars().design().name, "tubular-bells") == 0;
  // Every bar instrument tunes each stroke so (the owner, 2026-11-26: struck pitched instruments
  // "should tune with jyrki-spectral usually"): the celesta, the glockenspiel, the marimba, the
  // xylophone and the music box as the tubular bells, a bar not ringing set where its own partials
  // meet the band's, within the same limit (PJ_BARS_TUNE 0: the tubular bells only, as before).
  static const bool kAllTune = knob("PJ_BARS_TUNE", 1) > 0;
  if (tubular || kAllTune) {
    static const bool spectral = [] {
      const char* t = std::getenv("PJ_BELLS_TUNING");
      return !t || std::strcmp(t, "tet12") != 0;
    }();
    const double lim = std::max(0.0, knobFrom("PJ_BELLS_TUNE_LIM", 15, 0, false, "a non-negative tuning limit (cents)"));
    const int pm = m_.bars().lowMidi() + key;
    if (spectral && band_ && !tunedToMaqam() && !m_.bars().ringing(key)) {
      double w = 0;
      const double c = pull(key, pm, &w);
      m_.bars().retune(key, w > 0 ? std::clamp(c, -lim, lim) : 0.0);
      if (knob("PJ_BELLS_LOG", 0) > 0)
        std::fprintf(stderr, "bells: key %d pull %+.1f c (weight %.3g) -> %+.1f c\n", pm, c, w, m_.bars().cents(key));
    }
    cents_[midi & 127] = m_.bars().cents(key);
  }
  // If this MIDI key was already held on a different bar (e.g., tubular-bells shifting between church
  // bell and tube across a cued_/band_ transition), release the old bar cleanly before re-binding.
  const int old = playedOn_[midi & 127];
  if (old >= 0 && old != key) {
    if (--held_[old] <= 0) {
      held_[old] = 0;
      down_[old] = false;
      int rk = 0;
      for (int i = 0; i < nRoll_; ++i)
        if (rollKeys_[i] != old) rollKeys_[rk++] = rollKeys_[i];
      nRoll_ = rk;
      if (!hold_) m_.bars().damper(old, true);
    }
  }
  // (the bells: a note let go dies out on the half pedal; the next stroke clears them all, the
  // dampers fully down on every key let go: the player moving on, not a smear)
  if (tubular && !hold_)
    for (int k = 0; k < m_.bars().keys(); ++k)
      if (!down_[k] && k != key && m_.bars().damperDepth(k) < 1) m_.bars().damper(k, true);
  articulate(midi, velocity, false);
  if (old == key && held_[old] > 0) --held_[old];  // (struck again on the same bar without a release)
  playedOn_[midi & 127] = key;
  ++held_[key];
  down_[key] = true;
  note_ = midi;
  blowing_ = true;
  m_.bars().damper(key, false);
  stroke(key, velocity, 1.0, clock_);
  // A roll: on the marimba and the xylophone a note the director says sounds long (its cue's
  // length: 0.8 s on the marimba, a quarter at 75 bpm, 0.45 on the quickly dying xylophone) is rolled while held, the
  // hands in turn (PJ_BAR_ROLL 0: never). A chord's notes struck within 30 ms roll together, the
  // left hand the lower half, the right the upper. A new note elsewhere ends the roll.
  static const bool kRoll = knob("PJ_BAR_ROLL", 1) > 0;
  const char* nm = m_.bars().design().name;
  const bool marimba = std::strcmp(nm, "marimba") == 0, xylo = std::strcmp(nm, "xylophone") == 0;
  if (kRoll && cued_ && (marimba || xylo)) {
    const double len = cue_.v[kCueOwnLen];
    const bool chord = nRoll_ > 0 && clock_ - rollStart_ < 0.03;
    if (!chord) nRoll_ = 0;
    // A phrase's last note (PJ_BAR_ROLL_END, 1): a short one (under 1.2 s on the marimba, 0.8 on the xylophone) a
    // single stroke left to ring, as a player ends a phrase; a longer one rolled, the roll slowing out (rollStep).
    static const bool kRollEnd = knob("PJ_BAR_ROLL_END", 1) > 0;
    const bool ends = kRollEnd && cue_.v[kCuePhraseEnd] > 0.5f;
    const bool dup = std::find(rollKeys_, rollKeys_ + nRoll_, key) != rollKeys_ + nRoll_;
    if (len >= (xylo ? 0.45 : 0.8) && (dup || nRoll_ < 4) && !(ends && nRoll_ == 0 && len < (xylo ? 0.8 : 1.2))) {
      if (nRoll_ == 0) {
        rollEnds_ = ends;
        rollStart_ = clock_;
        rollVel_ = velocity;
        hand_ = 0;
        // Strokes a second: a marimba's low bars rolled slower (they ring), its top and the
        // xylophone quicker: 7 at C3 to 12 at C6 on the marimba, 12 to 16 on the xylophone.
        const double u = std::clamp((midi - 48) / 36.0, 0.0, 1.0);
        rollRate_ = xylo ? 12 + 4 * u : 7 + 5 * u;
        rollNext_ = clock_ + 1 / rollRate_;
      }
      if (!dup) {
        rollKeys_[nRoll_++] = key;
        std::sort(rollKeys_, rollKeys_ + nRoll_);
      }
      rollUntil_ = std::max(nRoll_ > 1 || dup ? rollUntil_ : 0.0, clock_ + len);
    }
  } else {
    nRoll_ = 0;
  }
}

void BarsPlayer::seed(unsigned s) {
  rng_.reseed(s == 0 ? 0xba7501ULL : streamSeed(Stream::kBarsRoll, s));
}

// One stroke on key at this velocity, x scale of its speed, at time t.
void BarsPlayer::stroke(int key, int velocity, double scale, double t) {
  const BarDesign& d = m_.bars().design();
  const double v = std::clamp(velocity, 1, 127) / 127.0;
  const double dynNow = std::clamp(dyn_ + breathCtl_, 0.0, 1.0);
  const double speed = scale * (d.speedLo + (d.speedHi - d.speedLo) * std::pow(v, d.speedPow)) * (0.7 + 0.6 * dynNow);
  // (With the hard face the player strikes a little lighter: the change of face is heard as a
  // brighter, harder stroke more than a louder one. With PJ_BELLS_DYN the rawhide curve spans the
  // full dynamic range and 0.85 avoids a level dip at the velocity-100 face switch.)
  static const double ease = knob("PJ_BELLS_HARD_EASE", knob("PJ_BELLS_DYN", 1) > 0 ? 0.85 : 0.75);
  const int face = faceFor(velocity);
  const bool second = face == 1 && d.key[key].mallet2 > 0;
  // (A wound mallet: the yarn takes the soft strokes as it always did, a hard one goes through
  // to the core: x1.04 of the hardness at velocity 64, x1.17 at 100, x1.35 at 127; hardness
  // factors on K^(1/3.5), as the vibraphone's (the contact's own law for a p of 2.5; the marimba's yarn is 1.5, the
  // numbers as heard and approved). Full up to B3, none from C5: above, the yarn's
  // contact is as long as the bar's period, and a firmer one raises the fundamental itself (C5
  // +11 dB at 127, the key table's dynamics); the players' upper mallets are the harder ones.)
  const double wound = d.velHard * std::clamp((72.0 - (d.lowMidi + key)) / 12.0, 0.0, 1.0);
  const double woundHard = wound > 0 ? std::pow(1 + wound * 0.35 * v * v * v, 3.5) : 1.0;
  // (The stroke a little lighter for it, x the stiffness factor^-0.3, the hardness^-1.05, so the harder head adds its highs more than
  // its level: at 127 C3 -1 dB, C4 +2, F#4 +3.5; PJ_MARIMBA_VELHARD_KEEP.)
  static const double keep = knob("PJ_MARIMBA_VELHARD_KEEP", 0.3);
  const double sp = speed * std::pow(woundHard, -keep);
  // (Velocity-stiffening contact on face 0: moves K with velocity without attenuating the strike speed.)
  const double stiff = !second && (d.velStiffLo != 1.0 || d.velStiffHi != 1.0)
                           ? d.velStiffLo * std::pow(d.velStiffHi / d.velStiffLo, std::pow(v, d.velStiffPow))
                           : 1.0;
  m_.bars().strike(key, second ? sp * ease : sp, face, woundHard * stiff);
  if (knob("PJ_ROLL_LOG", 0) > 0)
    std::fprintf(stderr, "barstroke %.4f key %d%s\n", t, key, scale < 0.95 ? " roll" : "");
  lastStroke_ = t;
  struck(key, v * scale);
}

// The roll's next strokes, due by time t: one hand's mallets on its share of the notes, the
// hands in turn; the strokes a little lighter than the note's first (x0.8), the right hand
// leading (x1.0 against the left's x0.9), each stroke within +-6 % and +-8 % of a stroke's time
// (two hands, not a machine). The level follows the director's line (dyn_ + breathCtl_) through the note.
//   A phrase's last note's roll slows out: from 40 % of the note on, to 0.55 of its rate at the end (an eased
// curve), and its last stroke comes by 85 % of the note so that the bar rings out alone, as a player lets a
// phrase end.
void BarsPlayer::rollStep(double t) {
  while (nRoll_ > 0 && t >= rollNext_) {
    double p = 0, slow = 1;
    if (rollEnds_) {
      p = (rollNext_ - rollStart_) / std::max(0.1, rollUntil_ - rollStart_);
      const double x = std::clamp((p - 0.4) / 0.6, 0.0, 1.0);
      slow = 1 - 0.45 * x * x * (3 - 2 * x);
    }
    if (rollNext_ > rollUntil_ - 0.5 / (rollRate_ * slow) || (rollEnds_ && p > 0.85)) { nRoll_ = 0; break; }
    const int half = nRoll_ / 2;
    const int from = nRoll_ == 1 ? 0 : hand_ == 0 ? 0 : half, to = nRoll_ == 1 ? 1 : hand_ == 0 ? half : nRoll_;
    for (int i = from; i < to; ++i)
      if (down_[rollKeys_[i]]) stroke(rollKeys_[i], rollVel_, 0.8 * (hand_ ? 1.0 : 0.9) * (1 + 0.06 * rng_.sym()), rollNext_);
    hand_ ^= 1;
    rollNext_ += (1 + 0.08 * rng_.sym()) / (rollRate_ * slow);
  }
}

void BarsPlayer::noteOff(int midi) {
  // (the bar it struck, whatever keyOf says by now; a bar two held keys share by octaves is damped when the last lets go)
  const int on = playedOn_[midi & 127], key = on >= 0 ? on : keyOf(midi);
  playedOn_[midi & 127] = -1;
  if (on >= 0 && held_[key] > 0) --held_[key];
  if (held_[key] > 0) return;
  down_[key] = false;
  {  // (a rolled note let go: out of the roll)
    int k = 0;
    for (int i = 0; i < nRoll_; ++i)
      if (rollKeys_[i] != key) rollKeys_[k++] = rollKeys_[i];
    nRoll_ = k;
  }
  if (hold_) { stop_[key] = false; return; }
  // The tubular bells: the player half-pedals a note let go, the felt only touching the tube, so
  // it dies out (PJ_BELLS_HALFPEDAL, 0.2 of the full damper: ~1.7 s to -60 dB on a tube's strike
  // note) unless the next stroke comes, which clears it (noteOn). 1: the full damper at once.
  // A release the director marked a stop (stopNext: a clashing harmony comes) takes the full damper.
  static const float kHalf = float(knob("PJ_BELLS_HALFPEDAL", 0.2));
  const bool tubular = std::strcmp(m_.bars().design().name, "tubular-bells") == 0;
  m_.bars().damper(key, tubular && !stop_[key] ? kHalf : 1.0f);
  stop_[key] = false;
}

bool BarsPlayer::struckShape(StruckShape* s) const {
  s->name = m_.instrument().name, s->pieces = m_.bars().keys(), s->low = m_.bars().lowMidi();
  return true;
}

void BarsPlayer::struckNow(StruckFrame* f) const {
  f->ring.resize(size_t(m_.bars().keys()));
  for (int k = 0; k < m_.bars().keys(); ++k) f->ring[size_t(k)] = m_.bars().swing(k);
}

void BarsPlayer::setHold(bool h) {
  if (h == hold_) return;  // (the pedal where it was: a half-pedalled bell stays so)
  hold_ = h;
  for (int k = 0; k < m_.bars().keys(); ++k)
    if (h) m_.bars().damper(k, false);
    else if (!down_[k]) m_.bars().damper(k, true);
}

void BarsPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    if (nRoll_ > 0) rollStep(clock_ + i / fs_);
    m_.process(out + i, m);
  }
  clock_ += n / fs_;
  blowing_ = !m_.bars().asleep();
}

}  // namespace pajupilli
