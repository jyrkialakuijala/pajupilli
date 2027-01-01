#include "director.h"
#include "guitarinst.h"
#include "compass.h"
#include "heard.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "knob.h"
#include "songclock.h"
#include "vmath.h"
#include "maqam.h"

namespace pajupilli {

namespace {
constexpr double kPiHalf = 1.5707963267948966;
// (Whether the nylon guitar answers the pitch wheel: PJ_NYLON_BEND, 0 as before 2026-12-03.)
bool nylonBend() {
  static const bool k = knob("PJ_NYLON_BEND", 1) > 0;
  return k;
}
// A hammer's and a pull's depth against a picked note's: nylon, steel, the electrics, driven.
const double kHammer[4] = {0.19, 0.21, 0.19, 0.19}, kPull[4] = {0.30, 0.255, 0.23, 0.23};  // (a little under a picked note; steel: no pickup to hear it)
}

bool guitarInstrument(const Instrument& inst) {
  return std::strcmp(inst.name, "nylon-guitar") == 0 || std::strcmp(inst.name, "flamenco-guitar") == 0 ||
         std::strcmp(inst.name, "clean-guitar") == 0 ||
         std::strcmp(inst.name, "muted-guitar") == 0 || std::strcmp(inst.name, "overdriven-guitar") == 0 ||
         std::strcmp(inst.name, "distortion-guitar") == 0 || guitarHarmonics(inst) ||
         std::strcmp(inst.name, "steel-guitar") == 0 || std::strcmp(inst.name, "slide-guitar") == 0 ||
         jazzGuitarInstrument(inst);
}

bool jazzGuitarInstrument(const Instrument& inst) { return std::strcmp(inst.name, "jazz-guitar") == 0; }

bool guitarHarmonics(const Instrument& inst) { return std::strcmp(inst.name, "guitar-harmonics") == 0; }

namespace {
GuitarSpec specFor(const Instrument& inst) {
  if (std::strcmp(inst.name, "steel-guitar") == 0 || std::strcmp(inst.name, "slide-guitar") == 0) return steelGuitar();
  if (jazzGuitarInstrument(inst)) return jazzGuitar();
  const bool isFlam = std::strcmp(inst.name, "flamenco-guitar") == 0;
  if (std::strcmp(inst.name, "nylon-guitar") != 0 && !isFlam) return electricGuitar(inst.name);
  GuitarSpec g = classicalGuitar();
  if ((isFlam || flamencoPiece()) && knob("PJ_FLAMENCO_BODY", 1) > 0) {
    // The flamenco guitar (OrchestraReview, guitars 7): cypress back and sides and a thinner spruce top, a lower bridge
    // and action: a lighter box above the air mode (its plates x0.75 under the bridge: more of the string's pull taken
    // and given out at once), the notes shorter (the strings' losses x1.25), the attack drier and brighter.
    for (size_t i = 1; i < g.body.size(); ++i) g.body[i].mass *= 0.75;
    for (GuitarString& st : g.str) { st.loss0 *= 1.25; st.loss1 *= 1.25; }
  }
  return g;
}
}  // namespace

GuitarModel::GuitarModel(const Instrument& inst) : Tube(inst), g_(inst.fs, specFor(inst)) {
  {
    // (PJ_GTR_TUNING / PJ_GTR_CAPO named: the strings so from the start, -inst too; -play's director: setTuning().)
    bool ft, fc;
    const GuitarTuning t = forcedTuning(&ft, &fc);
    if ((ft || fc) && !guitarHarmonics(inst) && !t.standard()) {
      tuning_ = t;
      g_ = Guitar(inst.fs, retuned(specFor(inst), t));
    }
  }
  // (PJ_EGTR_DI=1: the pickups' EMF itself, no amp: for looking at the guitar alone.)
  if (!g_.electric() || knob("PJ_EGTR_DI", 0) > 0) return;
  if (jazzGuitarInstrument(inst)) {
    // GM 27 (research/jazz_guitar.md 9.1-9.2): the jazz amp; the humbucker with the guitar's tone
    // control rolled back (the tone pot's resistance PJ_JAZZ_TONE kOhm in series with 22 nF across
    // the pickup), a 600 pF cable. And the archtop's own sound in the room, ~20 dB under the amp
    // (PJ_JAZZ_ACOUSTIC, dB re that; -60: none).
    amp_.reset(new GuitarAmp(inst.fs, GuitarAmp::jazz()));
    const GuitarSpec& s = g_.spec();
    const GuitarSpec::Pickup& p = s.pickups[s.select[0]];
    const int n = s.select[1] >= 0 ? 2 : 1;
    GuitarAmp::Source src{p.L / n, p.R / n, p.C * n, s.pots};
    src.Rt = 1e3 * knob("PJ_JAZZ_TONE", knob("PJ_JAZZ_VOICE", 0) >= 1 ? 150 : 45);
    src.Ct = 22e-9;
    amp_->connect(src, knob("PJ_JAZZ_CABLE", 600e-12));
    // (The jazz amp's output is ~37 dB under the Twin's at its settings: brought up here, past the
    // strip, whose levels are the amp's own, to the common loudness, the rest in levels_data.h.)
    constexpr double kJazzLevel = 74.0;
    kAmpOut_ = float(kJazzLevel * knob("PJ_EGTR_OUT", 1.0));
    kAcoustic_ = float(kJazzLevel * kAcousticCal_ * fastPow(10.0, knob("PJ_JAZZ_ACOUSTIC", 0) / 20));
    return;
  }
  // The amp: a clean clean 2x12 combo for GM 28; with a compressor in front for GM 29; a British stack
  // British crunch stack at crunch for GM 30; a high-gain amp SLO into a 60 W British 4x12, gated, for GM 31. What is plugged
  // in: the selected pickups' coils (two in parallel: half the inductance and resistance, twice
  // the capacitance), the pots.
  amp_.reset(new GuitarAmp(inst.fs, std::strcmp(inst.name, "muted-guitar") == 0        ? GuitarAmp::cleanComboComp()
                                    : std::strcmp(inst.name, "overdriven-guitar") == 0 ? GuitarAmp::crunchStack()
                                    : std::strcmp(inst.name, "distortion-guitar") == 0 ? GuitarAmp::slo()
                                                                                        : GuitarAmp::cleanCombo()));
  const GuitarSpec& s = g_.spec();
  const GuitarSpec::Pickup& p = s.pickups[s.select[0]];
  const int n = s.select[1] >= 0 ? 2 : 1;
  amp_->connect({p.L / n, p.R / n, p.C * n, s.pots}, knob("PJ_EGTR_CABLE", 470e-12));
  kAmpOut_ = float(knob("PJ_EGTR_OUT", 1.0));
}

void GuitarModel::riff() {
  if (!g_.electric()) return;
  GuitarSpec s = electricGuitar("overdriven-guitar");
  static const double kFrets = knob("PJ_RIFF_FRETS", 1.0);
  if (kFrets > 0) {
    // (A fingerpicker's setup, a little high: 1.7-2.2 mm over the 17th fret; kFrets scales it, lower is the larger.)
    static const double kAction[6] = {2.2e-3, 2.1e-3, 2.0e-3, 1.9e-3, 1.8e-3, 1.7e-3};
    s.fretContact = true;
    for (int i = 0; i < 6; ++i) s.action[i] = kAction[i] / kFrets;
    s.nutClear = 0.4e-3;
    s.relief = 0.2e-3;
  }
  // (A 1958 humbucker at the bridge, not GM 30's hot one: 4.2 H, 8 kOhm, a third less signal.
  // PJ_RIFF_PAF=0: the hot one.)
  if (knob("PJ_RIFF_PAF", 1) > 0) {
    GuitarSpec::Pickup& b = s.pickups[1];
    b.L = 4.2; b.R = 8.0e3; b.C = 120e-12; b.volts *= 0.67;
  }
  g_ = Guitar(instrument().fs, retuned(s, tuning_));
  g_.seedVoice(voice_);
  riffed_ = true;
  if (!amp_) return;  // (PJ_EGTR_DI)
  amp_.reset(new GuitarAmp(instrument().fs, GuitarAmp::cockedWah()));
  const GuitarSpec::Pickup& p = s.pickups[s.select[0]];
  const int n = s.select[1] >= 0 ? 2 : 1;
  amp_->connect({p.L / n, p.R / n, p.C * n, s.pots}, knob("PJ_EGTR_CABLE", 470e-12));
  // (As loud as the stack on the same riff: kRiffTrim, K-weighted.)
  constexpr double kRiffTrim = 0.71;
  kAmpOut_ = float(kRiffTrim * knob("PJ_EGTR_OUT", 1.0));
  seedVoice(voice_);
}

void GuitarModel::setTuning(const GuitarTuning& t) {
  if (t == tuning_) return;
  tuning_ = t;
  if (riffed_) { riff(); return; }
  g_ = Guitar(instrument().fs, retuned(specFor(instrument()), t));
  g_.seedVoice(voice_);
  nanSeen_ = 0;
}

void GuitarModel::resetAir() {
  Tube::resetAir();
  g_.reset();
  if (amp_) amp_->reset();
  last_ = 0;
  side_.clear();
}

// The strings' sample: the tests' kick (testDrive) goes into them; a non-finite state they caught
// and cleared clears the rest too (the amp, the filters), counted as a reset.
float GuitarModel::strings() {
  if (testDp_ != 0) { g_.kick(float(testDp_)); testDp_ = 0; }
  const float x = g_.sample();
  if (__builtin_expect(g_.nanResets() != nanSeen_, 0)) {
    nanSeen_ = g_.nanResets();
    if (nanSeen_ == 1 || nanSeen_ % 100 == 0)
      std::fprintf(stderr, "%s: a string's state not finite, all six set still (%d times by now)\n", instrument().name, nanSeen_);
    resetAir();
    ++resets_;
  }
  return x;
}

float GuitarModel::sample() {
  if (amp_ && kAcoustic_ > 0) {
    // (The jazz archtop: the amp, and the guitar's own sound under it.)
    last_ = amp_->process(strings()) * kAmpOut_ + kAcoustic_ * g_.acoustic();
    side_.push_back(0.0f);
    return finish(last_);
  }
  if (amp_) {
    double out = amp_->process(strings()) * kAmpOut_;
    // (PJ_GUITAR_HEADROOM=1, OrchestraReview Guitars #6: transparent odd-symmetric soft-knee
    // guard above 0.78 so dry v110-v127 muted/electric guitar strokes never exceed 1.0 while
    // pp..f and v80 calibration stay bit-identical; 0: raw.)
    static const bool kHeadroom = knob("PJ_GUITAR_HEADROOM", 1) > 0;
    if (kHeadroom) {
      const double ax = std::fabs(out);
      if (ax > 0.78) out = std::copysign(0.78 + 0.18 * std::tanh((ax - 0.78) / 0.18), out);
    }
    last_ = float(out);
    side_.push_back(0.0f);
    return finish(last_);
  }
  last_ = strings();
  side_.push_back(float(outScale()) * g_.side());
  return finish(last_);
}

GuitarPlayer::GuitarPlayer(GuitarModel& m) : Performer(m), m_(m) {
  std::fill(note_on_, note_on_ + Guitar::kStrings, -1);
  vibrato_ = knob("PJ_GUITAR_VIBRATO", 1.0);  // the left hand's vibrato (x; 0: none)
  pull_ = knob("PJ_GUITAR_PULL", 1.0);        // mending minor thirds (x 13 cents; 0: never)
  handSpeed_ = knob("PJ_GUITAR_STRUMSPEED", 1.4);  // the strumming hand across the strings (m/s)
  strumFree_ = knob("PJ_GUITAR_STRUMFREE", 0.05);  // how often a strum goes against the hand's swing
  sameAsLastBar_ = knob("PJ_GUITAR_STRUMBAR", 0.3);  // how often the last bar's way at this place wins over a different reading
  electric_ = m.guitar().electric();
  steel_ = std::strcmp(m.instrument().name, "steel-guitar") == 0 || std::strcmp(m.instrument().name, "slide-guitar") == 0;
  if (std::strcmp(m.instrument().name, "slide-guitar") == 0) {
    slide_ = true;
    // (PJ_SLIDE_BLUES=1, OrchestraReview Guitars #11: bottleneck blues keeps expressive blue
    // minor thirds unpulled and leans deeper into glass-slide vibrato; 0 restores prior pull/vib.)
    static const bool kSlideBlues = knob("PJ_SLIDE_BLUES", 1) > 0;
    if (kSlideBlues) {
      if (!std::getenv("PJ_GUITAR_PULL")) pull_ = 0.0;
      vibrato_ *= 1.25;
    }
  }
  muted_ = std::strcmp(m.instrument().name, "muted-guitar") == 0;
  distorted_ = std::strcmp(m.instrument().name, "distortion-guitar") == 0;
  driven_ = distorted_ || std::strcmp(m.instrument().name, "overdriven-guitar") == 0;
  chug_ = knob("PJ_EGTR_CHUG", 1.0);      // (GM 31: the palm on chugs, x its weight; 0: never)
  octave_ = knob("PJ_EGTR_OCTAVE", 1.0);  // (GM 31: the octave added to a power chord's root and fifth; 0: not)
  wide_ = knob("PJ_EGTR_WIDE", 1.0);      // (GM 31: the lead's wide vibrato, x 12-30 cents)
  // (Loud and driven, a string left free would ring up from the amp: the hands keep the strings
  // not being played muted.)
  if (driven_)
    for (int s = 0; s < Guitar::kStrings; ++s) m.guitar().damp(s, 60);
  letgo_ = knob("PJ_GUITAR_LETGO", 1.0);
  up_ = std::clamp(knob("PJ_GUITAR_UP", 1.0), 0.0, 1.0);
  hands1_ = knob("PJ_GUITAR_HANDS", 1.0);
  fingers_ = hands1_ > 0 ? knob("PJ_GUITAR_FINGERS", 1.0) : 0.0;
  if (electric_) handSpeed_ = knob("PJ_EGTR_STRUMSPEED", 1.75);  // a pick across the strings: 6 ms a string
  kPalm_ = knob("PJ_EGTR_PALM", 5.0);  // the palm's hold on an open string's fundamental (1/s)
  kRelease_ = knob("PJ_EGTR_MUTEDRELEASE", 25.0);
  feedback_ = knob("PJ_EGTR_FEEDBACK", 1.0);  // (the overdriven guitar's: 0 none, 1 as found)
  bloomGain_ = knob("PJ_EGTR_BLOOM", 2.0);
  holdAt_ = knob("PJ_EGTR_HOLDAT", 0.12);  // (when the note starts to be held, s)
  holdHz_ = knob("PJ_EGTR_HOLDHZ", 2500.0);  // (its modes held below this)
  if (driven_ && knob("PJ_RIFF", 1) >= 2) setRiff(RiffPlan{});  // (asked for: also live)
}

void GuitarPlayer::setTuning(const GuitarTuning& t) {
  m_.setTuning(t);
  if (driven_)  // (the new strings under the same hands: the ones not played kept muted)
    for (int s = 0; s < Guitar::kStrings; ++s) m_.guitar().damp(s, 60);
}

void GuitarPlayer::setRiff(const RiffPlan& plan) {
  riff_ = true;
  strokes_ = plan.strokes;
  chucks_ = plan.chucks;
  strokeAt_ = chuckAt_ = 0;
  riffT_ = -1e9;
  distorted_ = false;  // (no palm on the chugs, no added octaves)
  driven_ = true;
  feedback_ = 0;       // (short strokes at a record's level: nothing sings back)
  kFinger_ = knob("PJ_RIFF_DAMP", 160.0);  // (the plucking fingers back on a string, 1/s)
  std::fill(cutIn_, cutIn_ + Guitar::kStrings, -1.0);
  m_.riff();
  for (int s = 0; s < Guitar::kStrings; ++s) m_.guitar().damp(s, 60);
}

// The plan's stroke for a key now (within 40 ms; null: none).
const RiffStroke* GuitarPlayer::riffStroke(int midi) {
  if (strokes_.empty() || !SongClock::get().playing) return nullptr;
  const double now = SongClock::get().now;
  if (strokeAt_ >= strokes_.size() || strokes_[strokeAt_].t > now + 0.04) strokeAt_ = 0;
  while (strokeAt_ < strokes_.size() && strokes_[strokeAt_].t < now - 0.04) ++strokeAt_;
  const RiffStroke* best = nullptr;
  for (size_t i = strokeAt_; i < strokes_.size() && strokes_[i].t <= now + 0.04; ++i)
    if (strokes_[i].key == midi && (!best || std::fabs(strokes_[i].t - now) < std::fabs(best->t - now))) best = &strokes_[i];
  return best;
}

// The plan's dead hits that fall in the n samples to come (the clock tells the block's end).
void GuitarPlayer::riffTime(int n) {
  const SongClock& sc = SongClock::get();
  if (!sc.playing || chucks_.empty()) return;
  const double t = sc.now - n / fs_;
  if (std::fabs(t - riffT_) > 0.02) {  // (a start, or a jump)
    riffT_ = t;
    chuckAt_ = std::lower_bound(chucks_.begin(), chucks_.end(), t, [](const RiffChuck& c, double v) { return c.t < v; }) - chucks_.begin();
  }
  const double end = riffT_ + n / fs_;
  for (; chuckAt_ < chucks_.size() && chucks_[chuckAt_].t < end; ++chuckAt_) {
    const RiffChuck& c = chucks_[chuckAt_];
    bool ringing = !asked_.empty();
    for (int s = 0; s < Guitar::kStrings; ++s) ringing = ringing || held_[s];
    if (ringing || !due_.empty()) continue;  // (a key still down: not over a sounding string)
    // The left hand stays on the last shape without pressing; the fingers brush three strings
    // round it (four when strong), the thumb's way on the beat, the fingers' off it: 3 ms a string.
    int lo = 1, hi = 3;
    for (int s = 0, seen = 0; s < Guitar::kStrings; ++s)
      if (age_[s] < 1.0 && note_on_[s] >= 0) { if (!seen++) lo = s; hi = std::max(s, lo); }
    lo = std::clamp(lo - (ur() < 0.5 ? 1 : 0), 0, 3);
    hi = std::clamp(std::max(hi, lo + (c.strength > 0.7 ? 3 : 2)), lo + 2, 5);
    const double beat = sc.beat - std::floor(sc.beat);
    const bool down = beat < 0.1 || beat > 0.9 || std::fabs(beat - 0.5) < 0.1;
    const double in = std::max(0.0, c.t - riffT_);
    static const double kDepth = knob("PJ_RIFF_CHUCK", 1.0), kDead = knob("PJ_RIFF_DEAD", 150.0);
    for (int s = lo; s <= hi; ++s) {
      const int order = down ? s - lo : hi - s;
      Due d{};
      d.in = in + order * 0.003 * (0.8 + 0.4 * ur());
      d.string = s;
      d.fret = fretOf_[s] > 0 ? fretOf_[s] : std::clamp(int(hand_) + 1, 1, 9);  // (touched there, not pressed)
      d.depth = kDepth * (electric_ ? 2.4e-3 : 1.6e-3) * c.strength * (0.85 + 0.3 * ur());
      d.angle = down ? 0.35 : M_PI - 0.35;
      d.where = 0.75 + 0.15 * ur();
      d.how = 3;
      d.dead = kDead * (0.85 + 0.3 * ur());
      due_.push_back(d);
    }
  }
  riffT_ = end;
}

double GuitarPlayer::ur() {
  return rng_.unit();
}

// The key's level as the stroke's depth (2026-12-05). Until then the table moved the velocity: the nylon's row runs from
// -6.1 dB (G3) to +6.6 (C3), so a written 64 was picked as ~42 on G3 (on the flesh) and ~101 on C3 (nearly all nail):
// colour by the sample sets' key levels. Now the hand evens the scale as a guitarist does, with the same stroke, harder
// or lighter; the string and body are linear in the depth (the clean amp compresses ~1 %). What a hand cannot pull
// (PJ_GUITAR_KEYFORCE_MM, 5 mm; a hard stroke ~3) is given up evenly over the dynamics in dB, as velocityRemap does.
bool GuitarPlayer::voicesKeys() const {
  static const bool kOn = knob("PJ_GUITAR_KEYFORCE", 1) > 0;
  return kOn && !driven_ && !muted_ && (!electric_ || std::strcmp(m_.instrument().name, "clean-guitar") == 0);
}

double GuitarPlayer::keyDepth(int key, int velocity) const {
  double db = keyDb_[size_t(key & 127)];
  if (db == 0 || !voicesKeys()) return 1;
  static const double kMost = knob("PJ_GUITAR_KEYFORCE_MM", 5.0), kTop = 3.0;  // (mm: the most; a hard stroke's)
  const double over = db - 20 * std::log10(kMost / kTop);
  if (over > 0) db -= over * std::clamp(std::log10(std::max(1, velocity)) / std::log10(127.0), 0.0, 1.0);
  return std::pow(10.0, db / 20);
}

void GuitarPlayer::noteOn(int midi, int velocity) {
  if (steel_)
    for (int s = 0; s < Guitar::kStrings; ++s)
      if (!held_[s] && (idleMuted_[s] || note_on_[s] < 0)) {
        // (The hand lifts, but the strings not played are still touched lightly by the hands:
        // free, an open string answers a fretted note of its pitch nearly as loud as the note,
        // and stays where it is under a bend. PJ_STEEL_IDLE: its damping, 1/s.)
        static const double kIdle = knob("PJ_STEEL_IDLE", 3.0);
        idleMuted_[s] = false;
        // (A string just let go keeps the fingers that lie on it: lifted now, it would sound its open note under this one,
        // a beginner's pull-off.)
        bool letting = let_[s].on;
        for (const Due& d : due_) letting = letting || (d.string == s && d.how == 4);
        if (letting) { idleMuted_[s] = true; continue; }
        if (letgo_ > 0) m_.guitar().rest(s, nullptr, 0);  // (the fingers off it too)
        m_.guitar().damp(s, kIdle);
      }
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  if (asked_.empty()) {
    gapBefore_ = sinceNote_;
    // How busy the music has been: the gaps between strokes, the last few weighing most.
    pace_ += 0.3 * (std::min(gapBefore_, 3.0) - pace_);
  }
  asked_.push_back({midi, velocity});
  sinceNote_ = 0;
}

void GuitarPlayer::noteOff(int midi) {
  // (Let go before it was played: the stroke before it on this key, if one is held, is what ends; else the note is struck and
  // let go at once, play(). Until 2026-12-20 the new stroke was taken back and the old one left held, or nothing sounded.)
  bool holding = false;
  for (int s = 0; s < Guitar::kStrings; ++s) holding = holding || (held_[s] && note_on_[s] == midi);
  if (!holding)
    for (Asked& a : asked_)
      if (a.midi == midi && !a.gone) { a.gone = true; return; }
  if (chopMask_ && !hold_)
    for (int s = 0; s < Guitar::kStrings; ++s)
      if (((chopMask_ >> s) & 1) && note_on_[s] == midi) { chop(); break; }
  if (distorted_ && midi == pmRoot_ && pmHeld_ < 0) pmHeld_ = sinceNote_;  // (GM 31: how short it was)
  for (int s = 0; s < Guitar::kStrings; ++s)
    if ((note_on_[s] == midi || (octaveAdded_[s] && note_on_[s] == midi + 12)) && held_[s]) {
      held_[s] = false;
      if (chopped_[s]) continue;  // (under the palm already)
      if (joins_[s] && !hold_) { ring_[s] = 0.35; continue; }  // (it rings on into the slur or slide to come)
      // (On the muted guitar the palm is already on the string: the lifting finger lets it go
      // more gently.)
      // (Steel: while strumming the hands only ease off, the chord rings into the next. An open
      // string is stopped too, by the side of the picking hand: Jyrki, "G3 doesn't damp when I
      // release the key".)
      if (!hold_) release(s, steel_ ? (strumming_ > 0 ? 20 : 45) : riff_ ? kFinger_ : muted_ ? kRelease_ : electric_ ? 60 : 45);
    }
  if (steel_ && !hold_ && strumming_ <= 0) {
    // The last key let go: the picking hand's side comes down on all the strings, also those
    // that only rang along (a lone G3 is fretted on the D string, and the open G string answers
    // it for seconds on steel; Jyrki: "G3 doesn't damp when I release the key").
    bool any = false;
    for (int s = 0; s < Guitar::kStrings; ++s) any = any || held_[s] || ring_[s] > 0;
    if (!any && asked_.empty())
      for (int s = 0; s < Guitar::kStrings; ++s) {
        bool due = let_[s].on || chopped_[s];
        for (const Due& d : due_) due = due || (d.string == s && d.how == 4);
        if (!due) m_.guitar().damp(s, 45);
        idleMuted_[s] = true;
      }
  }
}

// (PJ_GUITAR_STRUMDEBUG: each stroke, and each key asked for that no string sounds)
void GuitarPlayer::tellStrum(int way, int strings) const {
  static const bool kTell = std::getenv("PJ_GUITAR_STRUMDEBUG") != nullptr;
  const SongClock& sc = SongClock::get();
  if (kTell) say(stderr, "  (%s %.3f s, beat %.2f: %s, %d strings, gap %.3f s, swing %.3f s)\n", inst_.name, sc.now, sc.beat, way > 0 ? "down" : "up", strings, gapBefore_, swing_);
}
void guitarNotPlayed(const char* who, int key, const char* why) {
  static const bool kTell = std::getenv("PJ_GUITAR_STRUMDEBUG") != nullptr || std::getenv("PJ_GHARM_DEBUG") != nullptr;
  if (kTell) say(stderr, "  (%s %.3f s: key %d not played: %s)\n", who, SongClock::get().now, key, why);
}

// The chop (handplan.h; PJ_GUITAR_CHOP): as the stroke's first key is let go, the heel of the strumming hand comes down on
// all six strings by the bridge, a little before the fingers ease off. It knocks them (a pad's push 3 cm from the saddle,
// a tenth of a millimetre or less: the "chk") and lies there: every string dies at PJ_GUITAR_CHOPRATE (1/s; 150, -20 dB in
// 15 ms, against the fingers' 45: the open strings too, which a lifting finger cannot stop) until struck again.
void GuitarPlayer::chop() {
  static const double kRate = knob("PJ_GUITAR_CHOPRATE", 150.0), kKnock = knob("PJ_GUITAR_CHOPKNOCK", 1.0);
  Guitar& g = m_.guitar();
  const double strength = std::clamp(0.3 + 0.5 * strumVel_, 0.3, 0.8);
  for (int s = 0; s < Guitar::kStrings; ++s) {
    for (size_t j = 0; j < due_.size();) if (due_[j].string == s && due_[j].how >= 4) due_.erase(due_.begin() + j); else ++j;
    let_[s].on = false;
    ring_[s] = 0;
    chopped_[s] = true;
    if (kKnock > 0 && (chopMask_ >> s) & 1) {
      Due d{};
      d.in = 0.002 * s * (0.8 + 0.4 * ur());  // (the heel lands from the bass side, a little rolled)
      d.string = s;
      d.fret = std::max(0, fretOf_[s]);
      d.depth = kKnock * 0.1e-3 * strength * (0.85 + 0.3 * ur());  // (0.35e-3: the knock rang 6 dB over the chord it ended)
      d.angle = 1.45;  // (into the top)
      d.where = 0.25;  // (by the saddle: the clamp's 3 cm)
      d.how = 3;
      d.dead = kRate * (0.85 + 0.3 * ur());
      due_.push_back(d);  // (not bare: on an electric it would be plucked by a finger, and not stopped, as until 2026-12-20)
    } else {
      g.damp(s, kRate * (0.85 + 0.3 * ur()));
    }
  }
  if (std::getenv("PJ_GUITAR_STRUMDEBUG")) say(stderr, "  (chopped by the palm: strings %x)\n", chopMask_);
  chopMask_ = 0;
}

void GuitarPlayer::setHold(bool h) {
  hold_ = h;
  if (!h)
    for (int s = 0; s < Guitar::kStrings; ++s)
      if (!held_[s] && note_on_[s] >= 0 && !let_[s].on) release(s, 45);
}

// A key's string let go: the finger eases off (5 ms), a tick as the string leaves the fret, then under what lies on it; or as
// before, by `rate` alone (the riff fingers, a strummed steel's chord ringing over, PJ_GUITAR_LETGO 0).
void GuitarPlayer::release(int s, double rate) {
  if (letgo_ <= 0 || riff_ || note_on_[s] < 0 || (steel_ && strumming_ > 0)) { m_.guitar().damp(s, rate); return; }
  Due d{};
  d.in = 0.005;
  d.string = s;
  d.fret = fretOf_[s];
  d.depth = 0.03e-3 * (0.5 + velOf_[s] / 127.0);
  d.how = 4;
  d.dead = rate;
  due_.push_back(d);
}

// (As the jazz guitarist's, src/jazzguitar.cc: the finger that held the note, most often a second one off its node; an open string
// under the picking fingers. A driven guitar's hands press firmer: its amp brings up what is left.)
void GuitarPlayer::letGo(int s) {
  Guitar& g = m_.guitar();
  const double L = g.spec().scale;
  const auto at = [&](double fret) { return L * std::exp2(-fret / 12.0); };
  Let& l = let_[s];
  l = Let{};
  l.on = true;
  const bool poor = ur() < (driven_ ? 1.0 / 40 : 1.0 / 15);
  const double hand = driven_ ? 2.2 : 1.0;
  const double firm = hand * (poor ? 0.45 : 0.8 + 0.4 * ur()) / std::max(0.2, letgo_);
  const double lay = driven_ ? 60 : muted_ ? 25 * (0.8 + 0.4 * ur()) : poor ? 9 : 26 * firm;
  const auto put = [&](double fret, double where, double width, double rate) {
    l.fret[l.n] = fret;
    l.r[l.n++] = {where, width, rate * firm};
  };
  const int f = int(std::lround(g.stopped(s)));
  if (f > 0) {
    const double y = f - 0.35 + 0.2 * ur();
    put(y, at(y), 0.014, 650);
    if (!poor) { const double z = y + 1.4 + 1.6 * ur() + (f < 4 ? 1.5 : 0.0); put(z, at(z), 0.012, 420); }
    if (!poor && f < 4) { const double z = y + 4 + 2 * ur(); put(z, at(z), 0.012, 320); }
  } else {
    put(-1, 0.09 + 0.06 * ur(), 0.014, 600);
    if (!poor) put(-1, 0.02 + 0.01 * ur(), 0.02, 900);
  }
  g.letGo(s, l.r, l.n, lay);
}

// The hand moves up the neck: fingers still lying on strings sweep along them.
void GuitarPlayer::shift(double frets) {
  if (letgo_ <= 0 || std::fabs(frets) < 2) return;
  for (Let& l : let_)
    if (l.on && l.n && l.fret[0] >= 0 && l.age < 0.25) { l.move = frets; l.t = 0; l.secs = std::clamp(0.02 + 0.012 * std::fabs(frets), 0.04, 0.12); }
}

// The plan's stroke for a key now (within 50 ms; null: none).
const JazzStroke* GuitarPlayer::planned(int key) {
  if (plan_.empty() || riff_ || !SongClock::get().playing) return nullptr;
  const double now = SongClock::get().now;
  if (planAt_ >= plan_.size() || plan_[planAt_].t > now + 0.05) planAt_ = 0;
  while (planAt_ < plan_.size() && plan_[planAt_].t < now - 0.05) ++planAt_;
  const JazzStroke* best = nullptr;
  for (size_t i = planAt_; i < plan_.size() && plan_[i].t <= now + 0.05; ++i)
    if (plan_[i].key == key && (!best || std::fabs(plan_[i].t - now) < std::fabs(best->t - now))) best = &plan_[i];
  return best;
}

// Whether the file bends the note of `key` starting now (setBent).
bool GuitarPlayer::bentNow(int key) {
  if (bentKeys_.empty() || !SongClock::get().playing) return false;
  const double now = SongClock::get().now;
  if (bentAt_ >= bentKeys_.size() || bentKeys_[bentAt_].first > now + 0.05) bentAt_ = 0;
  while (bentAt_ < bentKeys_.size() && bentKeys_[bentAt_].first < now - 0.05) ++bentAt_;
  for (size_t i = bentAt_; i < bentKeys_.size() && bentKeys_[i].first <= now + 0.05; ++i)
    if (bentKeys_[i].second == key) return true;
  return false;
}

// The hand's stroke now (a spread chord: from its first note to its last; null: none planned).
const HandStroke* GuitarPlayer::handNow() {
  if (hands_.empty() || riff_ || !SongClock::get().playing) return nullptr;
  const double now = SongClock::get().now;
  if (handsAt_ >= hands_.size() || hands_[handsAt_].t > now + 0.05) handsAt_ = 0;
  while (handsAt_ < hands_.size() && hands_[handsAt_].last < now - 0.05) ++handsAt_;
  const HandStroke* best = nullptr;
  double near = 0.05;
  for (size_t i = handsAt_; i < hands_.size() && hands_[i].t <= now + 0.05; ++i) {
    const double d = now < hands_[i].t ? hands_[i].t - now : now > hands_[i].last ? now - hands_[i].last : 0;
    if (d <= near) { near = d; best = &hands_[i]; }
  }
  return best;
}

// Which finger plucks string s: the `order`-th of `count` together, from the lowest.
int GuitarPlayer::finger(int s, int order, int count, bool line) {
  static const double kHome[5] = {1, 3, 4, 5, 5.6};
  int lo = 0, hi = 3;
  if (count > 1) {
    const int free = (count >= 5 ? 4 : 3) - (count - 1 - order);  // (the fingers left for the strings above)
    if (order == 0 && (s <= 3 || count >= 4)) return 0;
    lo = order == 0 ? 1 : lastFinger_ + 1;
    hi = std::max(lo, free);
    lo = std::min(lo, 4);
    hi = std::min(hi, 4);
  }
  int best = lo;
  double cost = 1e9;
  for (int f = lo; f <= hi; ++f) {
    double c = f == 0 ? (s <= 2 ? 0.0 : 1.3 * (s - 2)) : (line ? 0.25 : 0.9) * std::fabs(kHome[f] - s);
    if (f == 3 && line) c += 0.9;         // (a line: the index and the middle in turn)
    if (f > 0 && s <= 1) c += line ? 0.4 : 1.5;
    if (count == 1) c += (f ? 2.5 : 1.0) * std::clamp((0.3 - fingerAgo_[f]) / 0.3, 0.0, 1.0);  // (not the same one again at once)
    if (c < cost) { cost = c; best = f; }
  }
  return best;
}

// The bar in quarters: the file's meter (SongClock::beatsPerBar), up to eight; before 2026-12-05 four whatever the meter
// (PJ_GUITAR_BARMETER=0: so again).
double GuitarPlayer::barBeats() const {
  static const bool kMeter = knob("PJ_GUITAR_BARMETER", 1) > 0;
  return kMeter ? std::clamp(SongClock::get().beatsPerBar, 1.0, kSlots / 4.0) : 4.0;
}

// The bar's sixteenths: which one the song is at (the bar counted from the song's start), and the bar's number.
int GuitarPlayer::barSlot(double beat, int* bar) const {
  const double b = beat + 1.0 / 32, bb = barBeats();
  const int n = int(std::floor(b / bb));
  if (bar) *bar = n;
  return std::clamp(int((b - bb * n) * 4), 0, int(std::lround(bb * 4)) - 1);
}

// A strum, into this bar's pattern; a new bar makes this one the last.
void GuitarPlayer::noteStrum(int way) {
  const SongClock& sc = SongClock::get();
  if (!sc.valid) return;
  int bar;
  const int slot = barSlot(sc.beat, &bar);
  if (bar != bar_) {
    int n = 0;
    for (int w : thisBar_) n += w != 0;
    lastBarClear_ = bar == bar_ + 1 && n >= 3;
    std::copy(thisBar_, thisBar_ + kSlots, lastBar_);
    std::fill(thisBar_, thisBar_ + kSlots, 0);
    bar_ = bar;
  }
  thisBar_[slot] = way;
}

double strumAnchor() {
  static const double k = std::clamp(knob("PJ_GUITAR_STRUMANCHOR", 1.0), 0.0, 1.5);
  return k;
}

double strumAhead(const Instrument& inst, int strings, bool bare, bool together, int way, double speed) {
  if (strumAnchor() <= 0 || strings < 2) return 0;
  const bool electric = !guitarSpec(inst).pickups.empty(), steel = std::strcmp(inst.name, "steel-guitar") == 0;
  const double hand = electric ? knob("PJ_EGTR_STRUMSPEED", 1.75) : knob("PJ_GUITAR_STRUMSPEED", 1.4);
  double step = 0.0105 / hand;  // (the strings 10.5 mm apart: GuitarPlayer::play)
  if (steel && !bare && together) step /= 1 + 0.12 * (strings - 3.0);
  step /= std::max(0.2, speed);
  (void)way;
  // (the centre lies within the stroke: half its span by even weights; with room for the hand's 10 % and the weights' lean)
  return strumAnchor() * (0.6 * (strings - 1) * step * 1.1 + 0.001);
}

// Which string lies on the beat (Strumming.md 1.3 and 11; PJ_GUITAR_STRUMANCHOR, 1 since 2026-12-06, the owner: "guitar
// strumming got better"; 0: the first, as before). In -play the
// hand plan brings a stroke's keys `ahead` early (midifile.cc); the hand then waits so that the stroke's centre (its
// strings' onsets weighted by what each adds to the stroke's attack: anchorWeight) falls `anchor` of the way from its
// first string to that centre on the written time, each string's own spread and the up stroke's lean kept.
double GuitarPlayer::anchorWeight(const Due& d) {
  // (A pluck's energy goes with its depth squared; the key's own share of the depth (keyDepth) only evens the keys as
  // heard, so the stroke's depth before it is what each string adds to the stroke's loudness.)
  return d.stroke * d.stroke;
}

void GuitarPlayer::anchor(const HandStroke* hs, size_t due0) {
  static const bool kDebug = std::getenv("PJ_GUITAR_STRUMDEBUG") != nullptr;
  if (!hs || hs->ahead <= 0 || due_.size() <= due0) return;
  double first = 1e9, sw = 0, swt = 0;
  for (size_t j = due0; j < due_.size(); ++j) {
    const Due& d = due_[j];
    if (d.how != 0 || d.harm) continue;
    first = std::min(first, d.in);
    const double w = anchorWeight(d);
    sw += w;
    swt += w * d.in;
  }
  if (sw <= 0) return;
  const double centre = swt / sw, want = strumAnchor() * (centre - first), shift = std::max(0.0, hs->ahead - want);
  for (size_t j = due0; j < due_.size(); ++j) due_[j].in += shift;
  if (kDebug) {
    char line[160];
    std::snprintf(line, sizeof line, "  (anchor: %s %zu strings, first %.1f ms, centre +%.1f ms, came %.1f ms early, waits %.1f ms: centre at %+.1f ms;",
                  hs->way > 0 ? "down" : hs->way < 0 ? "up" : "?", due_.size() - due0, 1e3 * first, 1e3 * (centre - first), 1e3 * hs->ahead,
                  1e3 * shift, 1e3 * (centre + shift - hs->ahead));
    std::string all = line;
    for (size_t j = due0; j < due_.size(); ++j) {
      std::snprintf(line, sizeof line, " s%d %.1f/%.2f", due_[j].string, 1e3 * (due_[j].in - shift), 1e3 * due_[j].depth);
      all += line;
    }
    say(stderr, "%s)\n", all.c_str());
  }
}

void GuitarPlayer::play() {
  Guitar& g = m_.guitar();
  // (The open strings as tuned, the capo's fret their nut: src/gtrtune.h; frets counted from it.)
  int kOpen[Guitar::kStrings];
  for (int s = 0; s < Guitar::kStrings; ++s) kOpen[s] = m_.tuning().nut(s);
  const int top = kOpen[5] + g.frets();
  std::sort(asked_.begin(), asked_.end(), [](const Asked& a, const Asked& b) { return a.midi < b.midi; });
  // More notes than strings: keep the bass and the top (the melody), drop inner voices, a note
  // whose pitch class sounds elsewhere in the chord first.
  // With no doubling left (2026-12-05, PJ_GUITAR_DROPFIFTH; 0: the second lowest, as before): the bass's fifth, which the
  // bass's own partials give, then the inner voice crowded nearest its neighbour (a second's cluster, the hardest to finger).
  static const bool kDropFifth = knob("PJ_GUITAR_DROPFIFTH", 1) > 0;
  while (asked_.size() > size_t(Guitar::kStrings)) {
    size_t drop = 0;
    for (size_t i = 1; i + 1 < asked_.size() && !drop; ++i)
      for (size_t j = 0; j < asked_.size(); ++j)
        if (j != i && asked_[j].midi % 12 == asked_[i].midi % 12) { drop = i; break; }
    if (!drop && kDropFifth) {
      for (size_t i = 1; i + 1 < asked_.size() && !drop; ++i)
        if ((asked_[i].midi - asked_[0].midi) % 12 == 7) drop = i;
      int gap = 99;
      for (size_t i = 1; i + 1 < asked_.size() && !drop; ++i) gap = std::min(gap, std::min(asked_[i].midi - asked_[i - 1].midi, asked_[i + 1].midi - asked_[i].midi));
      for (size_t i = 1; i + 1 < asked_.size() && !drop; ++i)
        if (std::min(asked_[i].midi - asked_[i - 1].midi, asked_[i + 1].midi - asked_[i].midi) == gap) drop = i;
    }
    const size_t out = drop ? drop : 1;
    notPlayed(asked_[out].midi, "over six notes at once");
    asked_.erase(asked_.begin() + long(out));
  }
  // The distortion guitar (GM 31: research/distortion_guitar.md 8.1-8.2). A root and its fifth
  // low on the neck are a power chord: he adds the octave on the next string. And the palm on
  // the chugs: with no marks to read, he hears them from the notes. A low note (below A3) struck
  // again on the same root within 0.4 s, when the last stroke was let go early (held under
  // 0.25 s, or under 0.6 of the gap): the palm on the strings; not on an accent (15 steps louder
  // than the last), not while bending, not on a full chord. The first stroke of a run rings open.
  bool palm31 = false;
  int added = -1;  // (the octave he added)
  if (distorted_ && !asked_.empty()) {
    if (octave_ > 0 && asked_.size() == 2 && asked_[1].midi - asked_[0].midi == 7 && asked_[0].midi < 57) {
      added = asked_[0].midi + 12;
      asked_.push_back({added, asked_[1].velocity});
    }
    int vmax = 0;
    for (const Asked& a : asked_) vmax = std::max(vmax, a.velocity);
    const int root = asked_[0].midi;
    const bool again = root == pmRoot_ && gapBefore_ < 0.4;
    const bool clipped = pmHeld_ >= 0 && (pmHeld_ < 0.25 || pmHeld_ < 0.6 * gapBefore_);
    pmRun_ = again ? pmRun_ + 1 : 0;
    palm31 = chug_ > 0 && root < 57 && again && clipped && vmax < pmVel_ + 15 && std::fabs(roll_) < 0.02 && asked_.size() <= 3;
    pmRoot_ = root;
    pmVel_ = vmax;
    pmHeld_ = -1;
  }
  // Strumming? Many strings at once is a strum; so is a chord of three or
  // more while the hand is already strumming. (Strings that come one after
  // another within 60 ms are found stroke by stroke, below.)
  const HandStroke* hs = handNow();
  const bool bare = hs ? hs->bare && !driven_ && !muted_ : !electric_ && !steel_;
  // Bossa / fingerstyle block pinch (PJ_GUITAR_PINCH=1, OrchestraReview Guitars #3): on a bare-hand
  // guitar, a 3-4 note chord over a held thumb bass (or a 3-note treble block >= G3) is plucked
  // together by i-m-a with a few ms spread and no alternating up-strokes, not swept as a strum. (Played live: a part with a
  // hand plan has its blocks from there, handplan.h, PJ_GUITAR_BLOCK. Until 2026-12-20 over the plan's strums too.)
  static const bool kPinch = knob("PJ_GUITAR_PINCH", 1) > 0;
  const bool bassHeld = held_[0] || held_[1] || held_[2];
  const int loMidi = asked_.empty() ? 0 : asked_.front().midi;
  const bool pinchChord = kPinch && !hs && bare && (asked_.size() == 3 || asked_.size() == 4) &&
                          ((bassHeld && loMidi >= 52) || (asked_.size() == 3 && loMidi >= 55));
  const bool together = pinchChord ? false : (hs ? hs->strum && asked_.size() >= 3 : asked_.size() >= 5 || (asked_.size() >= 3 && strumming_ > 0));
  if (together) {
    // Which way. The strumming hand swings like a pendulum, down and up,
    // whether or not it touches the strings: a chord that comes one swing
    // after the last goes the other way, two swings after the same way
    // again (the hand passed over in between), and so on; the swing's
    // length is the shortest gap the chords have come at. After a longer
    // silence: down. When the song's beat is known, a chord on a beat is
    // most often down whatever the pendulum says, the first beat of the bar
    // nearly always. (Most often, not always: he is not a machine.)
    int way = 1;
    if (strumming_ > 0 && gapBefore_ < 1.6) {
      const int swings = std::max(1, int(std::lround(gapBefore_ / std::max(swing_, 0.08))));
      if (swings == 1) swing_ += 0.3 * (gapBefore_ - swing_);
      else if (gapBefore_ < 0.8 * swing_) swing_ = gapBefore_;
      way = (swings & 1) ? -strumWay_ : strumWay_;
      if (ur() < strumFree_) way = -way;
    } else {
      swing_ = 0.3;
    }
    const SongClock& sc = SongClock::get();
    if (sc.valid) {
      const double frac = sc.beat - std::floor(sc.beat), bb = barBeats(), inBar = std::fmod(sc.beat, bb);
      const bool onBeat = frac < 0.12 || frac > 0.88, first = inBar < 0.12 || inBar > bb - 0.12;
      if (onBeat && ur() < (first ? 0.97 : 0.85)) way = 1;
      // What the last bar did at this place, if its pattern was clear (three
      // strums or more): a small pull towards doing the same again.
      const int slot = barSlot(sc.beat);
      if (lastBarClear_ && lastBar_[slot] != 0 && lastBar_[slot] != way && ur() < sameAsLastBar_) way = lastBar_[slot];
    }
    if (hs && hs->way) way = hs->way;
    strumWay_ = way;
    strumming_ = 1.5;
    noteStrum(way);
    tellStrum(way, int(asked_.size()));
  }
  // (-reinstrument) A key under the low E: its octave and twelfth, pinched (the missing note's 2nd and 3rd partials).
  if (beyond_ && !together && asked_.size() <= 4) {
    std::vector<Asked> all;
    for (const Asked& a : asked_) {
      if (a.midi >= kOpen[0]) { all.push_back(a); continue; }
      const int key = a.midi;
      for (int up : {12, 19}) all.push_back({key + up, a.velocity, key, up == 12 ? 1 : 2});
    }
    if (all.size() <= size_t(Guitar::kStrings)) asked_ = all;
    std::stable_sort(asked_.begin(), asked_.end(), [](const Asked& a, const Asked& b) { return a.midi < b.midi; });
  }
  double chordVel = 0;
  for (const Asked& a : asked_) chordVel += std::clamp(a.velocity, 1, 127) / 127.0 / asked_.size();
  strumVel_ += (asked_.size() >= 3 ? 1.0 : 0.35) * (chordVel - strumVel_);
  bool taken[Guitar::kStrings] = {};
  int lowest = Guitar::kStrings, order = 0, minString = 0;
  double fretSum = 0;
  int fretted = 0;
  bool planLine = false;
  int skipped = 0, index = -1;
  const size_t count = asked_.size(), due0 = due_.size();
  bool idle = true;
  for (int s = 0; s < Guitar::kStrings; ++s) idle = idle && !held_[s];
  const bool lone = count == 1 && idle && gapBefore_ > 0.25;
  for (const Asked& a : asked_) {
    int midi = a.midi;
    const int key = a.key >= 0 ? a.key : a.midi;
    HarmonicSpot h;
    const FitPlace* fp = placeNow(places_, &placeAt_, key);
    if (fp && fp->string < 0) { notPlayed(key, "left out by the part's plan"); continue; }
    double hc = 0;
    const bool laid = fp && fp->n > 0 && !taken[fp->string] && harmonicAt(g.spec(), midi, fp->string, fp->n, hand_, &h, &hc);
    if (fp && fp->n == 0 && fp->string2 < 0) midi = fp->midi;
    // A key above the top fret: a harmonic at its pitch (natural, or touched 12 frets over a stopped note), as a guitarist
    // reaches a line's peak; folded down an octave only where none lies free. Before 2026-12-05 only with -reinstrument:
    // `-inst nylon-guitar -note 88` played 660 Hz. PJ_GUITAR_HIGHHARM=0: folded, as before.
    static const bool kHighHarm = knob("PJ_GUITAR_HIGHHARM", 1) > 0;
    if (laid || ((beyond_ || kHighHarm) && midi > top && harmonicSpot(g, midi, taken, hand_, &h))) {
      const double v = std::clamp(a.velocity, 1, 127) / 127.0;
      const double depth = std::min(5e-3, (0.12e-3 + 2.4e-3 * std::pow(v, 1.5)) * h.dig * (0.7 + 0.6 * std::clamp(dyn_, 0.0, 1.0)) * (0.93 + 0.14 * ur())) *
                           keyDepth(key, a.velocity);
      taken[h.string] = true;
      if (note_on_[h.string] >= 0) g.damp(h.string, 1500);
      due_.push_back({0.004 + order * 0.004, h.string, h.fret, depth, 0.25 + 0.1 * ur(), 0.0035 - 0.0015 * v, h.where * (0.95 + 0.1 * ur()), 0, 0.0});
      due_.back().harm = h.n;
      cutIn_[h.string] = -1;
      let_[h.string].on = glide_[h.string].on = joins_[h.string] = false;
      chopped_[h.string] = false;
      ring_[h.string] = 0;
      lineString_ = -1;
      if (pure_[h.string] != 0) g.bend(h.string, 0);
      gliss_[h.string].on = false;
      pullCents_[h.string] = pure_[h.string] = 0;
      note_on_[h.string] = key;
      octaveAdded_[h.string] = false;
      fed_[h.string] = 3;
      velOf_[h.string] = 0;
      held_[h.string] = true;
      age_[h.string] = 0;
      fretOf_[h.string] = h.fret;
      vibCents_[h.string] = 0;
      vibW_[h.string].setAngle(0);
      // (a harmonic does not bend, and leaves the chord's other strings to the wheel)
      if (order == 0) bendString_ = -1, bendSet_ = 0;
      lastMidi_ = -1;
      ++order;
      continue;
    }
    if (midi < kOpen[0] || midi > top) compassNote(Compass::kFolded, midi, kOpen[0], top);
    while (midi < kOpen[0]) midi += 12;
    while (midi > top) midi -= 12;
    // The string: free, near the hand, low on the neck, open where it can
    // be; above the string the chord's note below this one took.
    int best = -1;
    double cost = 1e9;
    for (int s = 0; s < Guitar::kStrings; ++s) {
      const int fret = midi - kOpen[s];
      if (fret < 0 || fret > g.frets() || taken[s]) continue;
      double c = fret == 0 ? -0.5 : std::fabs(fret - hand_) + 0.15 * fret;
      if (fret > 0 && std::fabs(fret - hand_) > 4) c += 3;       // out of the hand's reach: a shift
      if (lone) {
        // A note by itself with time around it will be made to sing: not on
        // an open string (it cannot be), and where vibrato is easy and
        // sounds best: the B and G strings between the fifth and tenth
        // fret, then the D and the high E.
        static const double kSing[Guitar::kStrings] = {4.0, 3.0, 1.2, 0.0, 0.0, 0.8};
        c = fret == 0 ? 6.0 : kSing[s] + (fret < 5 ? 0.8 * (5 - fret) : fret > 10 ? 0.5 * (fret - 10) : 0.0) + 0.1 * std::fabs(fret - hand_);
      }
      if (held_[s]) c += 6;                                      // a held note would be cut
      else if (note_on_[s] >= 0 && age_[s] < 0.4) c += 1.0;      // still ringing: rather let it
      if (s < minString) c += 4;                                 // the strings in the notes' order
      if (c < cost) { cost = c; best = s; }
    }
    const RiffStroke* plan = riff_ ? riffStroke(key) : nullptr;
    if (plan && plan->string >= 0 && !taken[plan->string] && midi - kOpen[plan->string] == plan->fret) best = plan->string;
    if (fp && fp->n == 0) {
      const int s = a.pinch == 2 ? fp->string2 : fp->string;
      if (s >= 0 && !taken[s] && midi - kOpen[s] >= 0 && midi - kOpen[s] <= g.frets()) best = s;
    }
    // A line's note as planned: its string; joined to the one before where that still sounds on it.
    const JazzStroke* jp = count == 1 && !together && !a.pinch && !(fp && (fp->glideSecs > 0 || fp->string2 >= 0)) ? planned(key) : nullptr;
    planLine = planLine || (jp && jp->string >= 0);
    const bool wheel = std::fabs(roll_) > 0.02;
    bool slur = false, slide = false, scoop = false;
    if (jp && jp->string >= 0 && kOpen[jp->string] + jp->fret == midi && !(fp && fp->n == 0 && fp->string >= 0 && fp->string != jp->string)) {
      const int b = jp->string;
      const bool there = b == lineString_ && note_on_[b] == lineKey_ && lineKey_ != key && (held_[b] || ring_[b] > 0);
      if (!held_[b] || there || note_on_[b] == key) best = b;
      slur = there && jp->how == JazzStroke::kSlur;
      slide = there && jp->how == JazzStroke::kSlide && fretOf_[b] > 0 && !wheel;
      scoop = best == b && jp->how == JazzStroke::kScoop && !wheel && jp->fret + jp->from >= 1;
    }
    double slideSecs = jp ? jp->secs : 0.05, scoopFrom = jp ? jp->from : 0;
    bool slideEven = jp && jp->even;
    if (slide_ && count == 1 && !together && !a.pinch && !wheel && !slur && !slide && !scoop) {
      // The bar: from the line's note before, still sounding on its string, it glides there, the string never
      // struck again (up to seven frets, most of the time); else the note may be scooped into from a fret or two below.
      // The glide's time grows with the way (a slide guitarist's 40 ms for a step, 140 for a fifth: research/steel_guitar.md).
      static const double kJoin = knob("PJ_GUITAR_SLIDE_JOIN", 0.7), kScoop = knob("PJ_GUITAR_SLIDE_SCOOP", 0.45);
      const int b = lineString_;
      if (b >= 0 && note_on_[b] == lineKey_ && lineKey_ != key && (held_[b] || ring_[b] > 0) && fretOf_[b] > 0 && !taken[b]) {
        const int f = midi - kOpen[b];
        if (f >= 1 && f <= g.frets() && std::abs(f - fretOf_[b]) <= 7 && ur() < kJoin) {
          best = b;
          slide = true;
          slideEven = true;
          slideSecs = std::clamp(0.025 + 0.016 * std::abs(f - fretOf_[b]), 0.04, 0.14);
        }
      }
      if (!slide && best >= 0 && midi - kOpen[best] >= 2 && ur() < kScoop) {
        scoop = true;
        scoopFrom = midi - kOpen[best] >= 3 && ur() < 0.3 ? -2 : -1;
        slideSecs = 0.05 + 0.05 * ur();
      }
    }
    // A note the file bends, placed on an open string (which no finger can push): the nearest free fretted place
    // instead, the line's join given up for it (setBent).
    if (best >= 0 && midi == kOpen[best] && bentNow(key)) {
      int alt = -1;
      double altCost = 1e9;
      for (int s = 0; s < Guitar::kStrings; ++s) {
        const int f = midi - kOpen[s];
        if (f <= 0 || f > g.frets() || taken[s] || held_[s] || s < minString) continue;
        const double c = std::fabs(f - hand_) + 0.15 * f;
        if (c < altCost) { altCost = c; alt = s; }
      }
      if (alt >= 0) {
        best = alt;
        slur = slide = scoop = false;
      }
    }
    if (best < 0) { notPlayed(key, "no string free for it"); continue; }
    const int fret = midi - kOpen[best], wasFret = fretOf_[best];
    taken[best] = true;
    minString = best + 1;
    ++index;
    if (hs && together && index == skipped && skipped < hs->skip && note_on_[best] == key && fretOf_[best] == fret && age_[best] < 2.5 && !let_[best].on && !glide_[best].on) {
      // (A light stroke does not reach down to this string: it rings on from the stroke before.)
      for (size_t j = 0; j < due_.size();) if (due_[j].string == best && (due_[j].how == 4 || due_[j].how == 5)) due_.erase(due_.begin() + j); else ++j;
      g.damp(best, 0);
      held_[best] = true;
      ring_[best] = 0;
      ++skipped;
      lowest = std::min(lowest, best);
      if (fret > 0) { fretSum += fret; ++fretted; }
      continue;
    }
    lowest = std::min(lowest, best);
    if (fret > 0) { fretSum += fret; ++fretted; }
    // The right hand. The thumb takes a chord's lowest note or any note on
    // the three bass strings: more flesh, pushed into the top (a rest
    // stroke); the fingers pluck more along it. A soft, single note's
    // fingers come one after another; a loud chord nearly together.
    const double v = std::clamp(a.velocity * (plan ? plan->vel : 1.0), 1.0, 127.0) / 127.0;
    const bool plucks = bare && fingers_ > 0 && !together && !(hs && hs->strum) && !a.pinch;
    int fing = plucks ? finger(best, order, int(count), jp && jp->string >= 0) : -1;
    // A tremolo: the same note on the same string again at once, the thumb's bass between or not. The ring finger, the middle
    // and the index in turn, each with its own touch (PJ_GUITAR_TREMOLO, x their differences; 0: the nearest free finger, the
    // ring and the middle, and the colours of any repeated note, as before 2026-12-31).
    static const double kTrem = std::clamp(knob("PJ_GUITAR_TREMOLO", 1.0), 0.0, 3.0);
    const bool trem = kTrem > 0 && fing > 0 && count == 1 && !electric_ && !steel_ && fretOf_[best] == fret && tremFinger_[best] > 0 && age_[best] < (lastFinger_ == 0 ? 0.32 : 0.17);
    // (Four notes after the bass, not three, are flamenco's: the thumb, then index, ring, middle, index. The round before tells.)
    static const bool kFour = knob("PJ_GUITAR_TREMOLO4", 1) > 0;
    if (trem) {
      if (lastFinger_ == 0) tremBefore_ = tremRound_, tremRound_ = 0;
      fing = lastFinger_ == 0 ? (kFour && tremBefore_ == 4 ? 1 : 3) : tremFinger_[best] == 1 ? 3 : tremFinger_[best] - 1;
      ++tremRound_;
    } else if (fing > 0) tremRound_ = 1;
    // A quick scale: a step (a third once it runs) from the note before, on the same string or the next, within 0.2 s: the index
    // and the middle in strict turn, whatever the string, each with its own touch as in a tremolo, milder (PJ_GUITAR_SCALEHAND, x
    // their differences; 0: the nearest free finger, mostly the ring and the middle, even the ring twice running, as before 2026-12-31).
    static const double kScale = std::clamp(knob("PJ_GUITAR_SCALEHAND", 0.8), 0.0, 3.0);
    const int step = lastMidi_ >= 0 ? std::abs(a.midi - lastMidi_) : 99;
    const bool run = kScale > 0 && fing >= 0 && count == 1 && !electric_ && !steel_ && !slur && !slide && step > 0 && step <= (scaleRun_ ? 4 : 2) && gapBefore_ < 0.2 &&
                     strokeString_[0] >= 0 && std::abs(best - strokeString_[0]) <= (scaleRun_ ? 2 : 1);
    if (run) fing = lastFinger_ == 1 ? 2 : 1;
    scaleRun_ = run || (scaleRun_ && (slur || slide));  // (a slur is the left hand's: the right goes on where it was)
    const bool thumb = fing >= 0 ? fing == 0 : (order == 0 && count > 1) || best < 3;
    const double depth = (0.25e-3 + 2.6e-3 * fastPow(v, 1.4)) * (0.7 + 0.6 * std::clamp(dyn_, 0.0, 1.0)) * (0.9 + 0.2 * ur());
    // Flesh alone when soft; a little nail from the middle; much, and its knock, at the hardest.
    // (PJ_NYLON_VOICE=1, OrchestraReview Guitars #5: classical players engage flesh+nail from mp
    // onward so mf-f notes carry clear nail brilliance while pp remains warm flesh; 0: as before.)
    static const bool kNylonVoice = knob("PJ_NYLON_VOICE", 1) > 0;
    const bool nylonBare = kNylonVoice && bare && !electric_ && !steel_;
    const double e = std::clamp(nylonBare ? (v - 0.14) / 0.56 : (v - 0.32) / 0.5, 0.0, 1.0), ease = e * e * (3 - 2 * e);
    const double nail = std::clamp((thumb ? (nylonBare ? 0.65 : 0.5) : (nylonBare ? 0.92 : 0.8)) * ease + 0.2 * (hardness_ - 1), 0.0, 1.0);
    const double clack = (thumb ? 0.5 : 1.0) * std::clamp((v - 0.84) / 0.16, 0.0, 1.0);
    const double angle = thumb ? 0.9 + 0.3 * ur() : 0.6 + 0.3 * ur();
    const double spread = count > 1 ? ((pinchChord ? 0.004 - 0.0025 * v : 0.009 - 0.006 * v) * (0.8 + 0.4 * ur())) : 0;
    double nailNow = nail, angleNow = angle, where = 1, depthNow = depth;
    if (count == 1) {
      // The same note again: each stroke its own.
      repeats_ = a.midi == lastMidi_ ? repeats_ + 1 : 0;
      if (repeats_ > 0) {
        const double slow = std::clamp((gapBefore_ - 0.15) / 0.5, 0.15, 1.0);  // how much room there is to change the hand
        const int dv = a.velocity - lastVel_;
        if (dv > 8) {            // an accent: a rest stroke, nearer the bridge
          angleNow = 1.15 + 0.2 * ur();
          where = 1 - 0.25 * slow;
          nailNow = std::min(1.0, nail + 0.15);
          depthNow *= 1.08;
        } else if (dv < -8) {    // falling away: towards the fingerboard, on the flesh
          where = 1 + 0.45 * slow;
          nailNow = std::max(0.0, nail - 0.3);
          angleNow = 0.45 + 0.2 * ur();
        } else if (!trem) {      // even: the fingers take turns, and the hand wanders
          nailNow = std::clamp(nail + ((repeats_ & 1) ? 0.14 : -0.10) - (repeats_ % 3 == 2 ? 0.2 : 0.0), 0.0, 1.0);
          angleNow = (repeats_ & 1) ? angle + 0.05 : angle - 0.05;  // (evenly loud: only the colour changes)
          static const double kWander[4] = {1.0, 1.3, 0.95, 0.78};
          where = 1 + (kWander[repeats_ & 3] - 1) * slow;
        }
      }
      // (He means them equally loud unless the velocities say otherwise:
      // further from the bridge or on the flesh the string is pulled deeper
      // for the same loudness.)
      // (On nylon the flesh alone no longer sounds less, PJ_NYLON_FOLLOW: nothing to make up for in a soft stroke; in a loud one
      // the nail's overtones are the difference still. From velocity 45 to 80; PJ_NYLON_FLESHUP=1: at all, as before 2026-12-31.)
      static const double kFleshAll = std::clamp(knob("PJ_NYLON_FLESHUP", 0.0), 0.0, 1.0);
      const double kFleshUp = std::max(kFleshAll, std::clamp((127 * v - 45) / 35, 0.0, 1.0));
      if (repeats_ > 0) depthNow *= fastPow(where, 0.9) * (1 + (nylonBare ? kFleshUp : 1.0) * 1.1 * std::max(0.0, nail - nailNow));
      lastMidi_ = a.midi;
      lastVel_ = a.velocity;
    } else {
      lastMidi_ = -1;
    }
    // A run of strings one after another across the guitar: this one the
    // third or later within 60 ms of the one before, the same way.
    bool strum = together;
    if (!together && !pinchChord && count <= 2) {
      const int way = strokeString_[0] >= 0 ? (best > strokeString_[0] ? 1 : best < strokeString_[0] ? -1 : 0) : 0;
      const int wayBefore = strokeString_[1] >= 0 && strokeString_[0] >= 0 ? (strokeString_[0] > strokeString_[1] ? 1 : strokeString_[0] < strokeString_[1] ? -1 : 0) : 0;
      // (a bass held under the fingers from before: an arpeggio over it, no strum. A strum's own first strings are held too, but
      // not for longer than it lasts: until 2026-12-20 they kept a bare hand's down stroke from being known as one)
      bool bassUnder = false;
      for (int s = 0; s < 3; ++s) bassUnder = bassUnder || (held_[s] && s != best && age_[s] > 0.12);
      const bool run = !(hs && !hs->strum && bare) && !(kPinch && bare && bassUnder) && way != 0 && way == wayBefore && strokeAgo_[0] < 0.06 && strokeAgo_[1] < 0.12;
      if (run) {
        strumming_ = 1.5;
        strumWay_ = way;
        if (!inRun_) {  // (once a stroke: at its third string)
          tellStrum(way, 3);
          noteStrum(way);
        }
      }
      inRun_ = run || (inRun_ && way == strumWay_ && strokeAgo_[0] < 0.06);
      // (While strumming, a string that follows its neighbour that closely is the hand's too.)
      strum = run || (!(hs && !hs->strum && bare) && strumming_ > 0 && way != 0 && strokeAgo_[0] < 0.06);
    }
    double delay = order * spread;
    if (strum) {
      // The hand passing over: over the soundhole, flat to the strings; the
      // nails' backs going down, the fingertip coming up.
      const bool down = strumWay_ > 0;
      const int place = together ? (down ? order : int(count) - skipped - 1 - order) : 0;  // how far into the stroke this string is
      // (Flesh and nail; coming up nearly all flesh. Whatever the velocity:
      // across the strings a nail gives, it is soft that way; its hard edge
      // and its knock belong to picking alone.)
      nailNow = down ? 0.40 + 0.1 * ur() : 0.15 + 0.1 * ur();
      angleNow = down ? 0.28 + 0.1 * ur() : kPiHalf * 2 - (0.22 + 0.1 * ur());   // along the top, the way the hand goes
      where = 1.45;
      // One hand, one stroke: every string gets much the same of it. How
      // deep the hand reaches is the chord's velocity as a whole (its notes'
      // mean, or for strings that come one by one the mean of the last few),
      // and much evened out: a strumming hand's loud and soft lie close
      // together. Going down the bass strings get a little more; coming up
      // the middle strings do, and the hand is gentle with the highest.
      const double vs = 0.3 + 0.5 * (together ? chordVel : strumVel_);
      depthNow = (0.2e-3 + 2.0e-3 * fastPow(vs, 1.3)) * (0.7 + 0.6 * std::clamp(dyn_, 0.0, 1.0)) * (0.95 + 0.1 * ur());
      const double mid = 1 - std::fabs(best - 2.5) / 2.5;
      depthNow *= down ? 1.0 + 0.15 * (5 - best) / 5.0 : 1.05 * (1 + 0.12 * mid) * (best == 5 ? 0.82 : 1.0);  // (the soft pad needs more of the string for its sound)
      if (together) delay = place * (0.0105 / handSpeed_) * (0.9 + 0.2 * ur());   // the strings 10.5 mm apart
    }
    if ((electric_ || steel_) && !bare) {
      // The pick. Notes together: one sweep, the strumming hand's way; a single note: down and
      // up in turn while they come quickly, down after a rest.
      int way;
      if (count > 1 || strum) {
        way = strum ? strumWay_ : hs && hs->way ? hs->way : 1;
        if (!together && !strum) delay = (way > 0 ? order : int(count) - 1 - order) * (0.0105 / handSpeed_) * (0.9 + 0.2 * ur());
      } else {
        if (order == 0) pickWay_ = jp && jp->way && up_ > 0 ? jp->way : gapBefore_ < 0.3 ? -pickWay_ : 1;
        way = pickWay_;
      }
      // How far: 0.1-3 mm, a strum's much evened; up strokes lighter. Where: 11 cm from the
      // saddle, a hard stroke nearer the bridge. Down: along the top and a little into it.
      const double vv = strum ? 0.3 + 0.5 * (together ? chordVel : strumVel_) : v;
      depthNow = (0.1e-3 + 2.9e-3 * std::pow(vv, 1.5)) * (0.7 + 0.6 * std::clamp(dyn_, 0.0, 1.0)) * (0.92 + 0.16 * ur()) * (way > 0 ? 1.0 : 0.85);
      where = (1.1 - 0.25 * v) * (0.93 + 0.14 * ur()) / 1.2;
      angleNow = way > 0 ? 0.25 + 0.1 * ur() : kPiHalf * 2 + 0.08 + 0.08 * ur();
      nailNow = std::clamp(0.0012 - 0.0006 * v, 0.0004, 0.002);  // (here: the pick's rise, s)
      if (steel_) {
        // The flatpick on steel: 0.1-2.7 mm, up strokes lighter; 10-13 cm from the saddle (the
        // soundhole's lower edge), the hardest nearer; a strum over the soundhole (15-16 cm),
        // its depth the chord's evened velocity, up strokes 2 dB under.
        const double dynK = (0.7 + 0.6 * std::clamp(dyn_, 0.0, 1.0)) * (0.92 + 0.16 * ur());
        if (strum) {
          depthNow = (0.2e-3 + 2.0e-3 * fastPow(vv, 1.3)) * dynK * (way > 0 ? 1.0 : 0.8);
          where = 1.3 * (0.95 + 0.1 * ur());
          // (a hand taking more strings moves faster: 8.6 ms a string at three, 5.5 at six)
          if (together) delay = (strumWay_ > 0 ? order : int(count) - skipped - 1 - order) * (0.0105 / (handSpeed_ * (1 + 0.12 * (double(count) - 3)))) * (0.9 + 0.2 * ur());
        } else {
          depthNow = (0.1e-3 + 2.6e-3 * std::pow(v, 1.5)) * dynK * (way > 0 ? 1.0 : 0.85);
          where = (1.08 - 0.25 * v - 0.17 * std::clamp((v - 0.85) / 0.15, 0.0, 1.0)) * (0.95 + 0.1 * ur());
        }
      }
      if (order == 0) bendString_ = -1, bendSet_ = 0;
      if (fret > 0) bendString_ = best, bendSet_ |= 1u << best;  // (an open string cannot be pushed: the highest fretted note bends)
    }
    Guitar::Touch hand;
    if (bare && (electric_ || steel_)) {
      static const double kSteelBare = knob("PJ_STEEL_BARE", 1.0), kSteelHand = knob("PJ_STEEL_BARESTRUM", 1.0), kElecBare = knob("PJ_EGTR_BARE", 1.0), kElecHand = knob("PJ_EGTR_BARESTRUM", 1.0);
      static const double kPad = knob("PJ_BARE_PAD", 0.35), kSlip = knob("PJ_BARE_SLIP", 0.22), kFloor = knob("PJ_BARE_NAIL", 0.5), kPlant = knob("PJ_BARE_PLANT", 0.6),
                          kPad2 = knob("PJ_BARE_PAD2", 0.22), kSlip2 = knob("PJ_BARE_SLIP2", 0.17), kFloor2 = knob("PJ_BARE_NAIL2", 0.65);
      depthNow *= steel_ ? (strum ? kSteelHand : kSteelBare) : strum ? kElecHand : kElecBare;
      // (As loud as the pick, string by string, at the same velocity.)
      depthNow *= strum ? (steel_ ? 0.67 : 1.33) : std::pow(10.0, -(steel_ ? 7.5 - 1.1 * best : 8.5 - 1.7 * best) / 20);
      // (A steel string is hard and thin: it lies on little of the finger and leaves it quickly, some nail always with it.)
      if (!strum) where *= 0.9;
      hand.pad = strum ? kPad2 : kPad;
      hand.slip = strum ? kSlip2 : kSlip;
      hand.plant = strum ? 1.0 : kPlant;
      hand.nail = strum ? kPad2 : 1.0;
      nailNow = (strum ? kFloor2 : kFloor) + (1 - (strum ? kFloor2 : kFloor)) * nailNow;
      if (strum && strumWay_ < 0) nailNow *= 0.75;
      // (The thumb down and some into the top; the fingers up and some away from it.)
      if (!strum) angleNow = thumb ? 0.35 + 0.2 * ur() : kPiHalf * 2 + 0.35 + 0.2 * ur();
      if (order == 0) bendString_ = -1, bendSet_ = 0;
      if (fret > 0) bendString_ = best, bendSet_ |= 1u << best;
    }
    // (The nylon guitar's fingers: the highest fretted note picked bends too.)
    if (!electric_ && !steel_ && nylonBend()) {
      if (order == 0) bendString_ = -1, bendSet_ = 0;
      if (fret > 0) bendString_ = best, bendSet_ |= 1u << best;
    }
    if (strum && hs && strumWay_ < 0) {
      // The up stroke of a strum: as a single one's, thrown as a down stroke is, the other way (along the top alone the bridge
      // and the pickup hardly hear it: 7-9 dB under); a little lighter. PJ_GUITAR_UPSTRUM (nylon: PJ_GUITAR_UPNYLON, dB).
      static const double kUpStrum = std::clamp(knob("PJ_GUITAR_UPSTRUM", 1.0), 0.0, 1.0), kUpNylon = knob("PJ_GUITAR_UPNYLON", 4.5);
      if (bare && !electric_ && !steel_) depthNow *= std::pow(10.0, kUpNylon / 20);
      else if (!bare) angleNow = kPiHalf * 2 + (1 - kUpStrum) * 0.12 + kUpStrum * (0.25 + 0.1 * ur());
    }
    if (fing >= 0) {
      // Whose finger: how strong, how wide, where along the string (the thumb ahead of the hand), how late.
      static const double kForce[5] = {0, 0, 0.25, -0.9, -1.9}, kAt[5] = {1.10, 1.0, 0.96, 0.92, 0.88}, kPad[5] = {1.4, 1.0, 1.05, 0.9, 0.75},
                          kNailW[5] = {1.5, 1.0, 1.0, 0.95, 0.9}, kSlip[5] = {1.25, 1.0, 0.97, 0.95, 0.9}, kEven[5] = {0.25, 0.25, 0.25, 0.5, 0.7};
      const double k = fingers_;
      const bool topNote = order == int(count) - 1;
      double db = k * (kForce[fing] + kEven[fing] * rng_.sym());
      if (hs) db += fing == 0 ? hs->thumb : topNote ? hs->melody : 0;
      depthNow *= std::pow(10.0, db / 20);
      where *= 1 + k * (kAt[fing] - 1);
      nailNow = std::clamp(nailNow * (1 + k * (fing == 0 ? -0.15 : fing == 3 ? 0.06 : fing == 4 ? -0.2 : 0.0)), 0.0, 1.0);
      hand.pad *= 1 + k * (kPad[fing] - 1);
      hand.nail *= 1 + k * (kNailW[fing] - 1);
      hand.slip *= 1 + k * (kSlip[fing] - 1);
      if (fing >= 3) delay += k * (fing == 3 ? 0.0012 : 0.0022) * (0.5 + ur());
      if (trem || run) {
        // (The index: the most flesh, further from the bridge, down into the top, a little late. The middle: the longest and
        // strongest, the plain tone. The ring finger: weaker, its nail first, nearer the bridge. Each one's strength drifts
        // slowly by itself, so that no two rounds are alike and yet each finger stays the same finger.)
        static const double kDb[4] = {0, -1.4, 0.9, 1.2}, kWhere[4] = {1, 1.16, 1.0, 0.90}, kNail[4] = {0, -0.22, 0.02, 0.16}, kIn[4] = {0, 0.18, 0, -0.12},
                            kEdge[4] = {1, 1.2, 1.0, 0.75}, kLate[4] = {0, 0.0035, 0.0010, 0}, kFlesh[4] = {1, 1.2, 1.0, 0.85};
        double& drift = tremDrift_[fing];
        drift = 0.85 * drift + 0.5 * rng_.sym();
        const double t = (trem ? kTrem : kScale) * k;
        nailNow = std::clamp(nailNow + t * kNail[fing], 0.0, 1.0);
        where *= 1 + t * (kWhere[fing] - 1);
        depthNow *= std::pow(10.0, t * (kDb[fing] + drift) / 20);
        angleNow += t * kIn[fing];
        hand.edge *= 1 + t * (kEdge[fing] - 1);
        hand.pad *= 1 + t * (kFlesh[fing] - 1);
        delay += t * kLate[fing] * (0.8 + 0.4 * ur());
      }
      // The nail's release on the nylon guitar (OrchestraReview, the Spanish maker's "brillo"): the string runs off the
      // nail's edge in about 0.15 ms at a mezzo-forte, quicker the faster the finger (the slide's length over its speed,
      // ~v^-0.5), not the 0.5 ms that held every partial above ~1.5 kHz down (the 3.15 kHz band of E3 at v90 -48 dB under
      // the peak; the steel guitar's bare finger 0.11 ms). The flesh's slip stays. PJ_NYLON_NAILSLIP: the quick release's length over the
      // old one's at v 0.7 (1: as long there, still shorter louder and longer softer).
      // The owner (2026-12-14): "both A and B are valid and show the ranges": the old release's colour at velocity 40 and
      // below, the quick one's at 100 and above, and between them a mix, 65 % of the quick one round 70 (PJ_NYLON_EDGEMIX),
      // the release times mixed.
      static const double kNylonSlip = knob("PJ_NYLON_NAILSLIP", 0.3), kEdgeMix = std::clamp(knob("PJ_NYLON_EDGEMIX", 0.65), 0.0, 1.0);
      if (!electric_ && !steel_) {
        tremFinger_[best] = fing;
        const double vel = 127 * v, w = vel <= 70 ? kEdgeMix * std::clamp((vel - 40) / 30, 0.0, 1.0) : kEdgeMix + (1 - kEdgeMix) * std::clamp((vel - 70) / 30, 0.0, 1.0);
        hand.edge *= 1 - w + w * kNylonSlip * std::clamp(std::pow(v / 0.7, -0.5), 0.75, 1.5);
      }
      if (!(scaleRun_ && (slur || slide))) fingerAgo_[fing] = 0, lastFinger_ = fing;
    } else if (hs && (strum || count > 1) && !a.pinch && !palm31) {
      depthNow *= std::pow(10.0, (hs->weight - (strum && bare && !electric_ && !steel_ ? 0.6 : 0.0)) / 20);
      delay = delay / std::max(0.2, hs->speed) + (together ? hs->late : 0);
    }
    double slip = 0.00015, width = 0.0008;
    if ((electric_ || steel_) && !bare && up_ > 0 && count == 1 && !strum && !palm31 && pickWay_ < 0) {  // (a chug: the hand lies at the bridge, lighter coming up)
      // The up stroke: the down stroke's line the other way, its depth kept; the string drawn over a rounder edge and more
      // contact (slower off it, wider), its fewer partials made up by the depth; a third of that in a run at 80 ms a note.
      static const double kUpSlip = knob("PJ_GUITAR_UPSLIP", 1.0), kUpWide = knob("PJ_GUITAR_UPWIDE", 4.0), kUpDeep = knob("PJ_GUITAR_UPDEEP", 0.1);
      const double d = std::clamp(0.33 + 0.67 * (gapBefore_ - 0.08) / 0.12, 0.33, 1.0);
      depthNow *= 1 + up_ * ((1 + kUpDeep * d) / 0.85 - 1);
      angleNow = kPiHalf * 2 + (1 - up_) * 0.12 + up_ * (0.25 + 0.1 * ur());
      slip *= 1 + up_ * d * kUpSlip * (steel_ ? 0.65 : muted_ ? 0.4 : 1.0);
      width *= 1 + up_ * d * kUpWide * (steel_ ? 0.65 : muted_ ? 0.4 : 1.0);
    }
    static const double kPickHold = knob("PJ_GUITAR_PICKHOLD", 1.0);
    const double hold = (electric_ || steel_) && up_ > 0 && count == 1 && !strum && note_on_[best] >= 0 && age_[best] < 3 && !muted_ && !distorted_ ? std::max(40.0, kPickHold * (steel_ ? 700 : 1500)) : 40;
    double palm = 0, palmAt = 0.012;
    if (muted_) {
      // The palm, laid on as the string is picked: the harder the stroke the lighter it lies and
      // the nearer the saddle (the hand lifts and draws back for an accent: from 1.4x at the
      // softest to 0.35x at the hardest); now and then (one stroke in six) it rests lighter by
      // itself; its place and weight a little different each time. The pick nearer the bridge.
      palm = kPalm_ * (1.6 - 1.25 * v) * (0.8 + 0.4 * ur()) * (ur() < 1.0 / 6 ? 0.45 + 0.2 * ur() : 1.0);
      palmAt = std::max(0.004, 0.009 + 0.008 * ur() - 0.005 * v);
      where *= 0.6;
    } else if (driven_) {
      where *= distorted_ ? 0.55 : 0.65;  // (a rock player picks over the bridge pickup: ~6 cm; a metal one ~4)
      if (palm31) {
        // GM 31's palm: right at the saddle (3-8 mm: lighter than the funk player's, the amp must
        // still hear a pitch), 0.9 of GM 29's weight; heavier as the run goes on, lighter when
        // picked hard; never twice the same.
        palm = chug_ * kPalm_ * 0.9 * (1.6 - 1.25 * v) * (0.85 + 0.3 * ur()) * (pmRun_ >= 2 ? 1.15 : 1.0);
        palmAt = 0.003 + 0.005 * ur();
      }
    }
    int how = 0;
    if (riff_ && electric_) {
      // Bare fingers: the thumb's side on the low three strings, the index and middle hooking the
      // upper ones outwards. A double stop is a pinch, the fingers a breath after the thumb.
      how = best <= 2 ? 1 : 2;
      const double k = (0.7 + 0.6 * std::clamp(dyn_, 0.0, 1.0)) * (0.94 + 0.12 * ur());
      static const double kThumb = knob("PJ_RIFF_THUMB", 2.2), kSnap = knob("PJ_RIFF_SNAP", 1.8);  // (mm at the hardest)
      depthNow = (0.15e-3 + (how == 1 ? kThumb : kSnap) * 1e-3 * std::pow(v, 1.5)) * k;
      angleNow = how == 1 ? 0.35 + 0.1 * ur() : -(1.0 + 0.15 * ur());  // (the thumb along and a little in; a hook out of the body)
      where = (how == 1 ? 0.85 : 0.75) * (0.95 + 0.1 * ur());          // (9-10 cm from the saddle)
      delay = order * 0.0025 * (0.8 + 0.4 * ur());
      palm = 0;
    }
    if (a.pinch) {  // (thumb and finger closing together)
      delay = a.pinch == 2 ? 0.0004 * ur() : 0.0;
      // (The octave's depth, so that both are as loud as a note of the low E's; the twelfth 60 % of it in sound, -4.4 dB.)
      const double low = knob("PJ_PINCH_LOW", muted_ ? 0.5 : driven_ ? 0.8 : steel_ ? 0.6 : electric_ ? 0.55 : 0.7);
      depthNow *= a.pinch == 1 ? low : knob("PJ_PINCH_HIGH", low * (muted_ ? 0.55 : driven_ ? 0.55 : steel_ ? 0.48 : electric_ ? 0.78 : 0.58));
      if (electric_) how = 1;
      strum = false;
    }
    if (pure_[best] != 0) g.bend(best, 0);
    gliss_[best].on = false;
    if (fp && fp->glideSecs > 0) gliss_[best] = {true, double(fret), fp->glideTo, std::max(0.03, fp->glideSecs - delay - 0.006), -(delay + 0.006), double(fret)};
    pure_[best] = a.pinch == 2 ? kPureFifth : 0;
    cutIn_[best] = plan && plan->cut > 0 ? plan->cut + delay : -1;
    pullCents_[best] = plan ? plan->pull : 0;
    if (slur || slide) {
      // The left hand alone: the finger comes down (or leaves the string sideways), taking some of what it sounded for 4 ms,
      // then its own light blow near the string's end; a slide is the string's own sound, moved.
      const double L = g.spec().scale;
      depthNow *= slur ? (fret > wasFret ? kHammer : kPull)[steel_ ? 1 : !electric_ ? 0 : driven_ ? 3 : 2] : 0;
      where = std::clamp(std::fabs(L * (std::exp2(-wasFret / 12.0) - std::exp2(-fret / 12.0))), 0.02, 0.06);
      how = slur ? 6 : 7;
      palm = 0;
      strum = false;
      delay = slur ? 0.004 : 0;
      if (slur) g.damp(best, 170);
    }
    for (int s = 0; s < Guitar::kStrings; ++s)  // (the string that rang on for a join that did not come there)
      if (s != best && ring_[s] > 0) { ring_[s] = 0; release(s, steel_ ? 45 : electric_ ? 60 : 45); }
    ring_[best] = 0;
    joins_[best] = (jp && jp->joins && best == jp->string) || (slide_ && count == 1 && !together && fret > 0);
    glide_[best].on = false;
    if (slide) glide_[best] = {true, slideEven, double(wasFret), double(fret), std::max(0.01, slideSecs), 0, -1e9};
    if (scoop) glide_[best] = {true, slide_, fret + scoopFrom, double(fret), std::max(0.01, slideSecs), -(delay + 0.002), -1e9};
    lineString_ = count == 1 && !strum ? best : -1;
    lineKey_ = key;
    let_[best].on = false;
    // Flamenco's rasgueado (HandStroke::rasg): each flick the nail's edge, out quick and hard; a golpe with the stroke's
    // first string, the ring finger's tap on the top (PJ_GUITAR_GOLPE N s at a mezzo-forte one; 0: none).
    bool flick = false;
    if (hs && hs->rasg > 0 && strum && !electric_ && !steel_) {
      static const double kGolpe = knob("PJ_GUITAR_GOLPE", 0.0015), kFlickEdge = knob("PJ_GUITAR_FLICKEDGE", 0.45);
      flick = true;
      static const double kFlickDb = knob("PJ_GUITAR_FLICKDB", -4.5);  // (one finger's flick, not the hand's weight: as loud as the strum it replaces)
      depthNow *= std::pow(10.0, kFlickDb / 20);
      hand.edge = kFlickEdge;
      nailNow = std::max(nailNow, 0.85);
      const double gu = ur(), gv = ur();  // (drawn whether it taps or not: PJ_GUITAR_GOLPE=0 changes nothing else)
      if (order == 0 && hs->golpe > -50 && kGolpe > 0) g.tap(kGolpe * std::pow(10.0, std::clamp(hs->golpe, -9.0, 6.0) / 20) * (0.9 + 0.2 * gu), 0.0025 + 0.001 * gv);
    }
    const double stroke = depthNow;
    depthNow *= keyDepth(key, a.velocity);
    due_.push_back({delay, best, scoop ? int(fret + scoopFrom) : fret, depthNow, angleNow, nailNow, where, strum ? (strumWay_ > 0 ? 1 : 2) : 0, (electric_ || steel_) && !bare ? 0.0 : clack, palm, palmAt, how});
    due_.back().bare = bare;
    due_.back().stroke = stroke;
    due_.back().finger = fing;
    due_.back().touched = fing >= 0 || flick;
    due_.back().touch = hand;
    due_.back().slip = slip;
    due_.back().hold = hold;
    due_.back().width = width;
    strokeAgo_[2] = strokeAgo_[1]; strokeString_[2] = strokeString_[1];
    strokeAgo_[1] = strokeAgo_[0]; strokeString_[1] = strokeString_[0];
    strokeAgo_[0] = 0; strokeString_[0] = best;
    note_on_[best] = key;
    chopped_[best] = false;
    octaveAdded_[best] = a.midi == added;
    fed_[best] = 0;
    velOf_[best] = a.velocity;
    bloomAt_[best] = 1.2 + 0.8 * ur();
    held_[best] = true;
    age_[best] = 0;
    fretOf_[best] = fret;
    // Whether this note will get the left hand's vibrato, how deep and how fast.
    static const double kString[Guitar::kStrings] = {0.0, 0.15, 0.7, 1.0, 1.0, 0.6};
    const double neck = std::clamp((fret - 2) / 5.0, 0.15, 1.0) * (fret > 0 ? 1 : 0);
    const bool will = lone ? kString[best] * neck > 0.1 : ur() < 0.35 + 0.55 * kString[best] * neck;
    vibCents_[best] = will ? vibrato_ * 14 * kString[best] * neck * (0.6 + 0.8 * ur()) : 0;
    // (GM 31's lead: a single fretted note from E3 up, held, may get a rock player's vibrato, wider than
    // the finger's usual: 12-30 cents. It was a quarter to a whole tone on every note: the owner,
    // 2026-11-29: "too much vibrato". PJ_EGTR_WIDE scales it, 3 as before.)
    if (distorted_ && count == 1 && a.midi >= 52 && fret > 0)
      vibCents_[best] = will ? vibrato_ * wide_ * (12 + 18 * ur()) * (best < 2 ? 0.6 : 1.0) : 0;
    vibHz_[best] = 5.0 + 1.2 * ur();
    if (slide_ && count == 1 && fret > 0) {
      // (The bar's vibrato: the hand rocks it along the string, both ways round the note, 20-40 c from peak to peak at
      // 5-7 Hz, on most held notes: research/steel_guitar.md. x the player's own vibrato, PJ_GUITAR_VIBRATO, deeper in the
      // blues, PJ_SLIDE_BLUES: both passed it by until 2026-12-20. Its rate is drawn as it begins, render().)
      static const double kSlideVib = knob("PJ_GUITAR_SLIDE_VIB", 1.0);
      vibCents_[best] = ur() < 0.85 ? vibrato_ * kSlideVib * (20 + 20 * ur()) : 0;
      (void)ur();  // (the rate once drawn here)
    }
    vibW_[best].setAngle(0);
    ++order;
  }
  anchor(hs, due0);
  if (together) {
    chopMask_ = 0;
    if (hs && hs->chop)
      for (size_t j = due0; j < due_.size(); ++j) chopMask_ |= 1u << due_[j].string;
  }
  // (Electric, undriven: beside a single line the strings not played lie under the hands, as the jazz guitarist's: free, an open
  // string answers the note it has a partial of and sounds on after it, 4 dB under. A chord or a strum: free again.)
  static const double kIdle = knob("PJ_EGTR_IDLE", 40.0);
  static const double kLineIdle = knob("PJ_STEEL_LINEIDLE", 12.0);
  if ((electric_ || steel_) && !driven_ && (steel_ ? kLineIdle : kIdle) > 0 && !hold_) {
    const bool line = count == 1 && !together && strumming_ <= 0 && (!steel_ || planLine);
    const double idle = steel_ ? kLineIdle : kIdle;
    for (int s = 0; s < Guitar::kStrings; ++s) {
      if (taken[s] || held_[s] || ring_[s] > 0 || let_[s].on) continue;
      if (note_on_[s] < 0) { if (line || !steel_) g.damp(s, line ? idle : 0); }  // (steel, no line: noteOn()'s own)
      else if (line && age_[s] > 0.3) g.damp(s, idle);
    }
  }
  if (fretted) shift(fretSum / fretted - 1 - hand_);
  if (fretted) hand_ += 0.6 * (fretSum / fretted - 1 - hand_);  // (the first finger a fret under the notes' middle)
  hand_ = std::clamp(hand_, 1.0, 14.0);
  asked_.clear();
}

double GuitarPlayer::heard(int q, double onset) {
  if (voice_ == 0) return Rng(streamSeed(Stream::kGuitarHeard, uint32_t(int64_t(onset * 1000)), uint32_t(q))).unit();
  if (heardAt_[size_t(q)] != onset) heardAt_[size_t(q)] = onset, heardU_[size_t(q)] = heardRng_.unit();
  return heardU_[size_t(q)];
}

void GuitarPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  Guitar& g = m_.guitar();
  riffTime(n);
  if (!asked_.empty()) {
    std::vector<int> gone;  // (struck and let go since the last block)
    for (const Asked& a : asked_) if (a.gone) gone.push_back(a.midi);
    play();
    for (int k : gone) noteOff(k);
  }
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    if (riff_)
      for (int s = 0; s < Guitar::kStrings; ++s)
        if (cutIn_[s] > 0 && (cutIn_[s] -= m / fs_) <= 0) {  // (the plucking fingers back on the string, the key still down)
          cutIn_[s] = -1;
          g.damp(s, kFinger_);
          held_[s] = false;
        }
    for (int s = 0; s < Guitar::kStrings; ++s) age_[s] += m / fs_;
    for (int s = 0; s < Guitar::kStrings; ++s) {
      if (ring_[s] > 0 && (ring_[s] -= m / fs_) <= 0) {  // (a join that did not come)
        ring_[s] = 0;
        joins_[s] = false;
        if (!hold_ && !held_[s]) release(s, electric_ ? 60 : 45);
      }
      Let& l = let_[s];
      if (!l.on) continue;
      if ((l.age += m / fs_) > 1.5) { l.on = false; continue; }
      if (l.move == 0 || l.t >= l.secs) continue;
      l.t += m / fs_;
      if ((l.tick += m / fs_) < 0.002 && l.t < l.secs) continue;
      l.tick = 0;
      const double x = std::min(1.0, l.t / l.secs), go = l.move * x * x * (3 - 2 * x), L = g.spec().scale;
      for (int j = 0; j < l.n; ++j)
        if (l.fret[j] >= 0) l.r[j].at = L * std::exp2(-std::clamp(l.fret[j] + go, 0.3, double(g.frets())) / 12.0);
      g.rest(s, l.r, l.n);
    }
    sinceNote_ += m / fs_;
    for (double& a : strokeAgo_) a += m / fs_;
    for (double& a : fingerAgo_) a += m / fs_;
    strumming_ = std::max(0.0, strumming_ - m / fs_);
    // The left hand's vibrato, on the notes that are held with nothing new
    // being played: in over 0.4 s, out at once when a note comes or the key
    // is let go.
    if ((++vibTick_ & 3) == 0) {
      const double step = 4 * m / fs_;
      static const double kPull[Guitar::kStrings] = {0.0, 0.3, 0.8, 1.0, 1.0, 0.8};  // how well each string can be pulled
      int heldNow = 0;
      for (int s = 0; s < Guitar::kStrings; ++s) heldNow += held_[s] ? 1 : 0;
      // A major chord's third the guitarist cannot lower: equal temperament has it 14 cents sharp, and a
      // finger only raises. So the root and the fifth are pushed up round it (13.7 and 15.6 cents: the
      // third then pure over the root, the fifth pure too), every string sounding them by the same: as
      // far as the stiffest of them gives, not at all if one is open. Against a root or a fifth another
      // part has just begun (the bass's), a third of it. PJ_GUITAR_MAJOR (1) scales it.
      static const double kMajor = knob("PJ_GUITAR_MAJOR", 1.0);
      int majorRoot = -1;
      double majorPush = 0;
      if (kMajor > 0 && pull_ > 0 && heldNow >= 2 && !tunedToMaqam()) {
        bool pc[12] = {};
        for (int o = 0; o < Guitar::kStrings; ++o)
          if (held_[o] && note_on_[o] >= 0) pc[note_on_[o] % 12] = true;
        for (int r = 0; r < 12; ++r)
          if (pc[r] && pc[(r + 4) % 12] && !pc[(r + 3) % 12] && !pc[(r + 8) % 12] && !pc[(r + 9) % 12]) { majorRoot = r; break; }
        if (majorRoot >= 0) {
          double give = 1;
          for (int o = 0; o < Guitar::kStrings; ++o) {
            if (!held_[o] || note_on_[o] < 0) continue;
            const int up = ((note_on_[o] - majorRoot) % 12 + 12) % 12;
            if (up == 0 || up == 7) give = std::min(give, fretOf_[o] > 0 ? kPull[o] : 0.0);
          }
          const SongClock& sc = SongClock::get();
          if (sc.valid)
            for (int q = 24; q < 108; ++q) {
              const int up = ((q - majorRoot) % 12 + 12) % 12;
              if (sc.now - sc.lastOn[q] > 2.0 || (up != 0 && up != 7)) continue;
              bool mine = false;
              for (int o = 0; o < Guitar::kStrings; ++o) mine = mine || (held_[o] && note_on_[o] == q);
              if (!mine) { give = std::min(give, 0.33); break; }
            }
          static const bool kBluesPush = knob("PJ_GUITAR_BLUESPUSH", 0) > 0;
          majorPush = blues_ && !kBluesPush ? 0.0 : kMajor * pull_ * give;
        }
      }
      // A chord the file bends (2026-12-05): every fretted string of the last gesture is pushed by the wheel, not its highest
      // alone (which split a bent power chord into two pitches); a pre-bent dyad let down likewise. PJ_GUITAR_CHORDBEND=0: the
      // highest only, as before. On the three-pickup solid-body (GM 28, 29) a chord bent down is a dive of the bar: every
      // string goes, the open ones too, each by its own stiffness against its pull: a saddle moved by dx changes a string's
      // tension by EA dx / L, its pitch by half of dT / T, and EA / T goes as sqrt(B / T) (B = pi^3 E d^4 / (64 T L^2)): low E
      // 1.08, A 0.68, D 0.44, G 1.00, B 0.63, high E 0.35 (the plain G and the low E furthest, the chord warping as a
      // bar's does), scaled so the strings held go down by the wheel on average. PJ_GUITAR_BAR=0: no bar (pushed alike);
      // PJ_GUITAR_BARSPREAD 0: every string alike.
      static const bool kChordBend = knob("PJ_GUITAR_CHORDBEND", 1) > 0;
      static const double kBar = knob("PJ_GUITAR_BAR", 1), kBarSpread = knob("PJ_GUITAR_BARSPREAD", 1);
      const bool chordBend = kChordBend && (bendSet_ & (bendSet_ - 1)) != 0;
      const bool bar = chordBend && kBar > 0 && electric_ && !driven_ && roll_ < 0;
      double barR[Guitar::kStrings] = {};
      if (bar) {
        double sum = 0;
        int n = 0;
        for (int s = 0; s < Guitar::kStrings; ++s) {
          const GuitarString& st = g.spec().str[s];
          barR[s] = std::pow(std::sqrt(st.B / st.tension), kBarSpread);
          if (held_[s] || (heldNow == 0 && (bendSet_ >> s & 1))) { sum += barR[s]; ++n; }
        }
        for (double& r : barR) r /= n > 0 ? sum / n : 1.0;
      }
      for (int s = 0; s < Guitar::kStrings; ++s) {
        if (glide_[s].on) continue;
        if (let_[s].on && !bent_[s]) { vib_[s] = mend_[s] = 0; continue; }  // (off its fret: nothing pushes it)
        // Feedback (the overdriven guitar): a loud note held alone (or in a dyad or power chord),
        // the player standing where it sings. From 0.12 s it holds (its modes below 2.5 kHz given
        // back what they lose); at its bloom time (1.2-2 s) it blooms: a low note into its octave or
        // twelfth, a middle one swells or goes to its octave, a high one swells.
        if (driven_ && feedback_ > 0 && held_[s] && heldNow <= 3 && velOf_[s] >= 50) {
          if (fed_[s] == 0 && age_[s] > holdAt_) {
            fed_[s] = 1;
            g.hold(s, holdHz_, 1.0, 4.0);
          } else if (fed_[s] == 1 && age_[s] > bloomAt_[s]) {
            fed_[s] = 2;
            const double f = g.frequency(s);
            int k = 1;
            if (f < 150) k = ur() < 0.55 ? 2 : 3;
            else if (f < 300) k = ur() < 0.6 ? 1 : 2;
            // (Grown towards where the note began: bloomGain_ times what the fundamental has
            // now; a harmonic to 0.8 of that, the rest still held while it grows, then let go a
            // second and a half later: the note turns into its harmonic.)
            if (k == 1) g.sustain(s, 1, 1, bloomGain_ * feedback_, 1.5, 0);
            else g.sustain(s, k, 1, 0.8 * bloomGain_ * feedback_, 2.5, 1);
            bloomK_[s] = k;
          } else if (fed_[s] == 2 && bloomK_[s] > 1 && age_[s] > bloomAt_[s] + 1.5) {
            fed_[s] = 3;
            g.hold(s, 0, 0, 0);
          }
        }
        // It comes in once the note has been sounding a while with nothing
        // else played since (what came within 150 ms of its start belongs to
        // the same gesture): after 0.6 s; sooner, 0.45 s, when the music has
        // been busy; later, 0.9 s, and slower, when it has been slow.
        const double slow = std::clamp((pace_ - 0.6) / 0.9, 0.0, 1.0), busy = std::clamp((0.6 - pace_) / 0.35, 0.0, 1.0);
        // (Under the bar sooner: the slide's vibrato is part of the note's voice, in after a quarter to a third of a second.)
        const double after = slide_ && fretOf_[s] > 0 ? 0.25 + 0.1 * slow : 0.6 + 0.3 * slow - 0.15 * busy;
        // The guitarist listens to the band too: another part's note begun
        // since then counts as something happening if it lies near this
        // note: surely within an octave, not at all two octaves off, and
        // between them the less the further (an octave and a half: as
        // often as not).
        double since = sinceNote_;
        const SongClock& clock = SongClock::get();
        if (clock.valid && note_on_[s] >= 0) {
          for (int q = std::max(0, note_on_[s] - 24); q <= std::min(127, note_on_[s] + 24); ++q) {
            const double ago = clock.now - clock.lastOn[q];
            if (ago < 0 || ago >= since) continue;
            const double w = std::clamp((24 - std::abs(q - note_on_[s])) / 12.0, 0.0, 1.0);
            // (the draw fixed by the note and its onset: the same each time it is looked at)
            if (heard(q, clock.lastOn[q]) < w) since = ago;
          }
        }
        // (After such a note the hand waits again, as long as it waited at first.)
        const bool on = held_[s] && vibCents_[s] > 0 && age_[s] > after && (since > age_[s] - 0.15 || since > after);
        if (on && vib_[s] <= 0) vibHz_[s] = slide_ && fretOf_[s] > 0 ? 5.2 + 1.6 * ur() : (5.3 - 0.8 * slow + 0.5 * busy) * (0.94 + 0.12 * ur());
        vib_[s] = on ? std::min(1.0, vib_[s] + step / 0.4) : std::max(0.0, vib_[s] - step / 0.05);
        // With nothing else to do, the hand also mends a minor third: equal
        // temperament's is 16 cents narrower than the pure 6 : 5, and a
        // finger can only raise a note: so the upper note of a minor third
        // (against another string of the guitar, or a note the band has
        // just played under it) is pulled up most of the way, and held there.
        double want = 0;
        const bool calm = held_[s] && fretOf_[s] > 0 && kPull[s] > 0 && age_[s] > 0.7 * after && (since > age_[s] - 0.15 || since > after);
        if (calm && pull_ > 0 && !tunedToMaqam()) {
          // The chord, as it sounds on the guitar's strings and in what the
          // band has just played: a minor chord is a root with its minor
          // third (and not one that is only the upper part of a major chord:
          // its third and fifth, or its fifth and seventh, are a minor third
          // apart too, and those are right as the frets have them). In it,
          // above equal temperament: the minor third 13 cents, the minor
          // seventh 17 (a pure fifth over that third), the major seventh 11,
          // the major thirteenth (the sixth) 18.
          bool pc[12] = {};
          for (int o = 0; o < Guitar::kStrings; ++o)
            if (held_[o] && note_on_[o] >= 0) pc[note_on_[o] % 12] = true;
          if (clock.valid)
            for (int q = 24; q < 108; ++q)
              if (clock.now - clock.lastOn[q] < 2.0) pc[q % 12] = true;
          const int p = note_on_[s] % 12;
          for (int r = 0; r < 12; ++r) {
            if (!pc[r] || !pc[(r + 3) % 12] || pc[(r + 4) % 12]) continue;
            if (pc[(r + 8) % 12]) continue;                           // r is the major third of a chord sounding
            if (pc[(r + 5) % 12] && pc[(r + 9) % 12]) continue;       // r is the fifth of a major chord sounding
            const int up = ((p - r) % 12 + 12) % 12;
            want = std::max(want, pull_ * kPull[s] * (up == 3 ? 13.0 : up == 10 ? 17.0 : up == 11 ? 11.0 : up == 9 ? 18.0 : 0.0));
          }
          // In a major chord (a root with its major third): the ninth, 4
          // cents (two pure fifths up from the root).
          for (int r = 0; r < 12; ++r)
            if (pc[r] && pc[(r + 4) % 12] && ((p - r) % 12 + 12) % 12 == 2) want = std::max(want, pull_ * kPull[s] * 4.0);
        }
        if (calm && majorPush > 0) {
          const int up = ((note_on_[s] - majorRoot) % 12 + 12) % 12;
          if (up == 0) want = 13.7 * majorPush;
          else if (up == 7) want = 15.6 * majorPush;
          else if (up == 2) want = 17.6 * majorPush;  // (the ninth, two pure fifths over the raised root)
        }
        mend_[s] += (want - mend_[s]) * std::min(1.0, step / (want > mend_[s] ? 0.25 : 0.06));
        // (A pitch bend: the left hand pushing the last string picked; up to two semitones.)
        // (Steel: only up, there is no bar: a wheel rocked both ways is a finger vibrato that
        // returns to the note and never goes under it. Jyrki: "only up the pitch, never down".)
        // (Nylon likewise only up: its strings are pushed as the steel's, further for the same pitch,
        // PJ_NYLON_BEND 0: the wheel not answered, as before.)
        const bool upOnly = steel_ || !electric_;
        double pushed = 0;
        if (electric_ || steel_ || nylonBend()) {
          const double w = 200 * (upOnly ? std::max(0.0, roll_) : roll_);
          if (bar) pushed = w * barR[s];
          else if (chordBend ? (bendSet_ >> s & 1) != 0 : s == bendString_) pushed = w;
          // (While fingers push strings, the hand lies on the others: a bend is played muted round it, every guitarist's
          // first lesson in bending. Free, an open string beside a bent D4 + G4 answered both with its 2nd partial at
          // -15 dB and rang on at the unbent pitch under the bend. PJ_GUITAR_BENDMUTE: that hand's damping, 1/s, as
          // the electric's idle hand beside a line; 0: free, as before 2026-12-05. Not under the bar: every string goes.)
          static const double kBendMute = knob("PJ_GUITAR_BENDMUTE", 40.0);
          const bool pushing = chordBend ? (bendSet_ >> s & 1) != 0 : s == bendString_;
          if (kBendMute > 0 && !bar && !hold_ && std::fabs(w) > 6 && !held_[s] && !pushing && ring_[s] <= 0 && !let_[s].on)
            g.damp(s, kBendMute);
        }
        // (The riff's pull: in from 30 to 110 ms, then half let back over the next 0.3 s.)
        if (riff_ && pullCents_[s] > 0 && fretOf_[s] > 0 && held_[s] && std::fabs(roll_) < 0.02) {
          const double u = std::clamp((age_[s] - 0.03) / 0.08, 0.0, 1.0), w = std::clamp((age_[s] - 0.14) / 0.3, 0.0, 1.0);
          pushed += pullCents_[s] * u * u * (3 - 2 * u) * (1 - 0.5 * w * w * (3 - 2 * w));
        }
        // (A file's mod wheel, General MIDI's vibrato: the same finger on a held fretted string, its
        // push up to PJ_GUITAR_WHEEL cents at the full wheel (40: +-20 c round its middle, the plucked
        // bass's +-23; 0: not read, as before 2026-12-04); the deeper of it and the player's own.)
        static const double kWheel = knob("PJ_GUITAR_WHEEL", 40.0);
        const double wheelTo = held_[s] && fretOf_[s] > 0 ? kWheel * std::max(modWheel_, flutter_) : 0.0;
        wheelC_[s] += (wheelTo - wheelC_[s]) * std::min(1.0, step / 0.06);  // (the hand eases into it and out: no step in pitch)
        const double wheelC = wheelC_[s];
        if (vib_[s] <= 0 && mend_[s] < 0.05 && std::fabs(pushed) < 0.5 && wheelC < 0.5) { if (vibW_[s].turns() != 0 || bent_[s]) { g.bend(s, pure_[s]); vibW_[s].setAngle(0); bent_[s] = false; } continue; }
        vibW_[s].turn(step, vibHz_[s]);  // (the finger's wheel, vibwheel.h)
        // (Pushed up and let back: never flat. On a mended note the vibrato is shallower.)
        const double vibC = std::max(vib_[s] * vibCents_[s], wheelC) * (mend_[s] > 1 ? 0.6 : 1.0);
        // (Under the bar the vibrato goes both ways round the note. On a note bent up, the finger lets it down and
        // pushes it back: it dips under the bent pitch and never goes past it, PJ_GUITAR_BENTVIB; else pushed up.)
        static const bool kBentVib = knob("PJ_GUITAR_BENTVIB", 1) > 0;
        const double wave = slide_ && fretOf_[s] > 0 ? -0.5 * vibW_[s].re() : kBentVib && pushed > 50 ? -(0.5 - 0.5 * vibW_[s].re()) : 0.5 - 0.5 * vibW_[s].re();
        g.bend(s, pure_[s] + pushed + mend_[s] + vibC * wave);
        bent_[s] = true;
      }
    }
    // A slide: the finger over the frets, resting a little on each.
    for (int s = 0; s < Guitar::kStrings; ++s) {
      Glide& q = glide_[s];
      if (!q.on || (q.t += m / fs_) <= 0) continue;
      const double x = std::min(1.0, q.t / q.secs), at = q.from + (q.to - q.from) * x * x * (3 - 2 * x);
      if (!q.even && q.last > -1e8 && std::lround(at) != std::lround(q.last)) g.crown(s, 0.07, 0.02);
      q.last = at;
      const double f = std::floor(at), step = std::clamp((at - f - 0.25) / 0.5, 0.0, 1.0);
      g.stop(s, x >= 1 ? q.to : slide_ ? at : f + step * step * (3 - 2 * step));
      if (slide_ && s < g.spec().wound) {
        // (The bar riding over the winding: its ridges a second (a 0.6 mm wrap wire), the zing 30-40 dB under the
        // note, as the fretless's fingertip; a plain string is smooth under glass.)
        const double L = g.spec().scale, p = x >= 1 ? q.to : at;
        const double v = slidePos_[s] >= 0 ? std::fabs(L * (std::exp2(-slidePos_[s] / 12) - std::exp2(-p / 12))) / (m / fs_) : 0.0;
        slidePos_[s] = x >= 1 ? -1 : p;
        static const double kZing = knob("PJ_GUITAR_SLIDE_ZING", 1.0);
        if (v > 0.03 && x < 1) g.rub(s, v / 0.6e-3, kZing * 1.6 * std::sqrt(std::min(v, 2.0) / 0.5));
        else g.rub(s, 0, 0);
      }
      if (x >= 1) q.on = false;
    }
    // A glissando: the finger pressed on, resting a little on each fret.
    for (int s = 0; s < Guitar::kStrings; ++s) {
      Gliss& q = gliss_[s];
      if (!q.on || (q.t += m / fs_) <= 0) continue;
      const double x = std::min(1.0, q.t / q.secs), at = q.from + (q.to - q.from) * x, f = std::floor(at), r = std::clamp((at - f - 0.25) / 0.5, 0.0, 1.0);
      if (std::lround(at) != std::lround(q.last)) g.crown(s, 0.014, 0.004);
      q.last = at;
      static const bool kHop = knob("PJ_GLISS_FRETS", 1) > 0;
      if (kHop) {
        const int on = x >= 1 ? int(std::lround(q.to)) : q.to < q.from ? int(std::ceil(at - 1e-6)) : int(std::floor(at + 1e-6));
        static const double kTick = knob("PJ_GLISS_TICK", 1);
        if (on != int(std::lround(g.stopped(s)))) {
          // (... and knocks on its crown, the harder the more it swings.)
          const double swing = std::min(1.5, g.modeAmp(s, 1) / 0.25);
          g.hop(s, on);
          if (kTick > 0 && swing > 0.02) g.pick(s, 0.016e-3 * kTick * swing * (0.6 + 0.8 * ur()), 0.015, 1.2, 0.0004, 0.004);
        }
      } else g.stop(s, x >= 1 ? q.to : f + r * r * (3 - 2 * r));
      fretOf_[s] = int(std::lround(at));
      if (x >= 1) q.on = false;
    }
    for (size_t j = 0; j < due_.size();) {
      if ((due_[j].in -= m / fs_) <= 0) {
        const Due d = due_[j];
        if (d.how >= 4) {
          due_.erase(due_.begin() + j);
          const double swing = electric_ ? g.modeAmp(d.string, 1) / 0.25 : g.modeAmp(d.string, 1) / 0.5, k = std::clamp(swing, 0.0, 1.6);
          if (d.how == 4) {
            if (held_[d.string] || hold_) continue;  // (struck again meanwhile)
            if (k * d.depth > 1e-7 && d.fret > 0) g.pick(d.string, k * d.depth, 0.02, 1.2, 0.0008, 0.008);
            if (bent_[d.string]) { g.bend(d.string, 0); bent_[d.string] = false; vibW_[d.string].setAngle(0); }
            pure_[d.string] = pullCents_[d.string] = 0;
            gliss_[d.string].on = glide_[d.string].on = false;
            letGo(d.string);
            if (k > 1 && d.fret > 0 && ur() < 0.3) {
              Due again = d;
              again.how = 5;
              again.in = 0.006 + 0.004 * ur();
              again.depth = 0.4 * k * d.depth;
              due_.push_back(again);
            }
          } else if (d.how == 5) {
            if (!held_[d.string] && let_[d.string].on) { g.pick(d.string, d.depth, 0.02, 1.2, 0.0008, 0.008); g.damp(d.string, driven_ ? 60 : 26); }
          } else if (d.how == 6) {
            plucked(d.string, PluckTouch::kLeft);
            g.fret(d.string, d.fret);
            g.mute(d.string, 0, 0.012);
            g.pick(d.string, d.depth, d.where, 1.4, 0.0012, 0.01);
          } else {
            g.damp(d.string, 0);
            g.mute(d.string, 0, 0.012);
          }
          continue;
        }
        {  // (-out_mp4: who strikes it, which way)
          const bool pick = (electric_ || steel_) && !d.bare && !riff_ && d.how == 0;
          const int hand = d.how == 1 ? PluckTouch::kThumb : d.how == 2 ? (d.string == 3 ? PluckTouch::kIndex : PluckTouch::kMiddle)
                           : pick ? PluckTouch::kPick : d.how == 3 || d.strum ? PluckTouch::kStrumming : d.finger >= 0 ? d.finger : PluckTouch::kFingers;
          plucked(d.string, hand, d.strum == 2 || (pick && std::cos(d.angle) < 0) ? -1 : 1, d.how == 3 ? PluckTouch::kDead : PluckTouch::kPlain);
        }
        g.fret(d.string, d.fret);
        if (pure_[d.string] != 0) g.bend(d.string, pure_[d.string]);
        if (d.harm) {
          g.mute(d.string, 0, 0.012);
          harmonicGesture(g, d.string, d.fret, d.harm, d.depth, d.where, electric_ ? d.angle : 1.0, d.nail * (electric_ ? 1.0 : 0.6), electric_ ? 1.0 : 1.7, electric_ || steel_ ? d.fret == 0 : false, rng_);
          due_.erase(due_.begin() + j);
          continue;
        }
        // Where the hand plucks: 12 cm from the bridge, nearer for a brighter sound.
        const double from = std::clamp(0.12 * std::exp2(1 - brightness_) * d.where, 0.03, 0.24);
        if (d.how == 3 && !electric_) {
          let_[d.string].on = false;
          g.pluckPad(d.string, d.depth, from, d.angle, 0.005, 0.0015, 0.0005);
          g.damp(d.string, d.dead);
        } else if (d.bare && (electric_ || steel_)) {
          if (electric_) g.mute(d.string, 0, 0.012);
          g.pluck(d.string, d.depth, from, d.angle, d.nail, d.strum, d.clack, &d.touch);
        } else if (steel_) g.pick(d.string, d.depth, from, d.angle, d.nail, d.width, d.slip, d.hold);
        else if ((riff_ || d.how) && electric_) {
          g.mute(d.string, muted_ ? d.palm : 0, 0.012);
          if (d.how == 2) g.pop(d.string, d.depth, from, d.angle, 0.0025, 0.0025, 0.00025);
          else if (d.how == 3) {
            g.pluckPad(d.string, d.depth, from, d.angle, 0.005, 0.0015, 0.0005);
            g.damp(d.string, d.dead);  // (the left hand lies on it)
          } else g.pluckPad(d.string, d.depth, from, d.angle, 0.006, 0.0025, 0.0006);
        } else if (electric_) {
          // (The palm lies across all six: the strings not played do not ring along either.)
          for (int s = 0; s < Guitar::kStrings; ++s) g.mute(s, d.palm, d.palmAt);
          g.pick(d.string, d.depth, from, d.angle, d.nail, d.width, d.slip, d.hold);
        }
        else g.pluck(d.string, d.depth, from, d.angle, d.nail, d.strum, d.clack, d.touched ? &d.touch : nullptr);
        due_.erase(due_.begin() + j);
      } else {
        ++j;
      }
    }
    m_.process(out + i, m);
  }
  blowing_ = !g.asleep() || !due_.empty();
}

// Over the top fret (guitarinst.h).
bool harmonicAt(const GuitarSpec& sp, int midi, int s, int n, double hand, HarmonicSpot* spot, double* cost) {
  int kOpen[Guitar::kStrings];  // (as the spec is tuned: src/gtrtune.h)
  for (int i = 0; i < Guitar::kStrings; ++i) kOpen[i] = int(std::lround(69 + 12 * std::log2(sp.str[i].f0 / 440)));
  static const struct { int n, up; double natural, touched; } kH[] = {
      {2, 12, 0.0, 3.5}, {3, 19, 0.5, 8.0}, {4, 24, 1.0, 10.0}, {6, 31, 10.0, 1e9}, {8, 36, 12.0, 1e9}, {5, 28, 14.0, 1e9}};
  const bool mag = !sp.pickups.empty() && sp.select[0] >= 0;
  for (const auto& h : kH) {
    if (h.n != n) continue;
    const int f = midi - kOpen[s] - h.up;
    if (f < 0 || f > sp.frets || (f > 0 && h.touched > 1e8)) return false;
    const double len = sp.scale * std::exp2(-f / 12.0), where = std::clamp(len / (2 * h.n), 0.03, 0.16);
    double ear = 1;
    if (mag) {
      double sum = 0, m = 0;
      for (int sel : {sp.select[0], sp.select[1]})
        if (sel >= 0 && sel < int(sp.pickups.size())) { sum += std::sin(h.n * M_PI * sp.pickups[sel].at[s] / len); ++m; }
      ear = std::fabs(sum) / std::max(1.0, m);
    }
    double c = f == 0 ? h.natural : h.touched + 0.12 * std::fabs(f - hand) + (f > 12 ? 0.1 * (f - 12) : 0.0);
    const double shape = std::max(0.03, ear * std::fabs(std::sin(h.n * M_PI * where / len)));
    c -= 0.7 * 20 * std::log10(shape);  // (near a node of the pickup's, or a weak place to pick: elsewhere if can be)
    // (Dug in where the pickup or the pick gives little of it, for the higher partials, and on an acoustic.)
    static const double kDig = knob("PJ_BEYOND_DIG", 0.8), kDigAc = knob("PJ_BEYOND_DIGAC", 1.0);
    *cost = c;
    *spot = {s, f, h.n, where, (mag ? kDig : kDigAc * (sp.frets < 20 ? 0.4 : 1.0)) * std::clamp(std::pow(shape, -0.9) * std::pow(h.n / 2.0, 0.6) * (mag ? std::exp2((midi - 88) / 18.0) : 1.0), 0.4, 4.0)};
    return true;
  }
  return false;
}

bool harmonicSpot(const Guitar& g, int midi, const bool* avoid, double hand, HarmonicSpot* spot) {
  double best = 1e8;
  for (int s = 0; s < Guitar::kStrings; ++s) {
    if (avoid && avoid[s]) continue;
    for (int n : {2, 3, 4, 6, 8, 5}) {
      HarmonicSpot h;
      double c = 0;
      if (harmonicAt(g.spec(), midi, s, n, hand, &h, &c) && c < best) { best = c; *spot = h; }
    }
  }
  return best < 1e7;
}

void harmonicGesture(Guitar& g, int string, int fret, int n, double depth, double from, double angle, double rise, double hold, bool nail, Rng& rng) {
  static const double kFlesh = knob("PJ_HARM_FLESH", 1.0);
  const double len = g.spec().scale * std::exp2(-fret / 12.0);
  if (kFlesh <= 0) {
    g.touch(string, n, (0.03 + 0.03 * rng.unit()) * (hold > 1 ? 1.8 : 1.0), hold > 1 ? 500 : 300, 0.004, rng.sym() * 0.0007);
    g.pick(string, depth, from, angle, rise);
    return;
  }
  // (The sum of three even draws: mostly near, seldom far.)
  const auto near3 = [&] { return (rng.sym() + rng.sym() + rng.sym()) / 3; };
  // The pad: 8-11 mm; off the node by a millimetre or two, less where the partial is high and the string short (it would not sound:
  // the hand that plays it aims closer), a touched one by feel alone: a little more.
  // Higher natural harmonics (n >= 3, 7th/5th frets; PJ_GUITAR_HARM_PURE=1, OrchestraReview Guitars #12):
  // sin^2(pi/n) shrinks on lower non-nodal partials (0.5 at n=4), so stronger node damping, closer aim,
  // slightly longer touch hold and firmer along-top contact push sub-partials >= 35 dB down while
  // leaving exact multiples of n (sin(k*pi/n) == 0) untouched; 0 restores prior damping bit-for-bit.
  static const bool kHarmPure = knob("PJ_GUITAR_HARM_PURE", 1) > 0;
  const double nScale = kHarmPure && n >= 3 ? 1.0 + 0.65 * (n - 2) : 1.0;
  const double aim = std::min(0.0028, 0.016 * len / n) * kFlesh * (kHarmPure && n >= 3 ? 0.6 : 1.0);
  const double off = near3() * aim * (fret ? 1.2 : 1.0);
  const double width = std::min((0.008 + 0.003 * rng.unit()) * kFlesh, 0.16 * len / n);
  const double rate = (190 + 160 * rng.unit()) * hold * nScale;
  const double secs = (0.024 + 0.034 * rng.unit()) * (hold > 1 ? 1.4 : 1.0) * (kHarmPure && n >= 3 ? 1.35 : 1.0);
  const double along = kHarmPure && n >= 3 ? 0.78 + 0.17 * rng.unit() : 0.45 + 0.25 * rng.unit();
  g.touchPad(string, n, secs, rate, width, off, along, near3() * 0.0006 * kFlesh);
  // The stroke: a pick's edge 2-3.5 mm on the string, a fingertip 6-9 mm; a few mm off the best place; its way across the string
  // never the same twice (both directions swing).
  const double draw = nail ? 0.0020 + 0.0015 * rng.unit() : 0.006 + 0.003 * rng.unit();
  const double at = std::clamp(from + near3() * 0.008 * kFlesh, 0.02, 0.45 * len);
  g.pick(string, depth * (hold > 1 ? 0.9 : 0.82), at, angle + (nail ? 0.18 : 0.35) * near3() + (nail ? 0.0 : 0.25), rise * (nail ? 1.0 : 1.25), draw * kFlesh);
}

GuitarSpec guitarSpec(const Instrument& inst) { return specFor(inst); }

const FitPlace* placeNow(const std::vector<FitPlace>& places, size_t* at, int key) {
  if (places.empty() || !SongClock::get().playing) return nullptr;
  const double now = SongClock::get().now;
  if (*at >= places.size() || places[*at].t > now + 0.07) *at = 0;
  while (*at < places.size() && places[*at].t < now - 0.07) ++*at;
  const FitPlace* best = nullptr;
  for (size_t i = *at; i < places.size() && places[i].t <= now + 0.07; ++i)
    if (places[i].key == key && (!best || std::fabs(places[i].t - now) < std::fabs(best->t - now))) best = &places[i];
  return best;
}

// GM 32 (guitarinst.h): every note a harmonic.
HarmonicsPlayer::HarmonicsPlayer(GuitarModel& m) : Performer(m), m_(m) {
  std::fill(note_on_, note_on_ + Guitar::kStrings, -1);
  rate_ = knob("PJ_GHARM_TOUCH", 300.0);  // the fingertip's hold on a mode moving under it (1/s)
  lift_ = knob("PJ_GHARM_LIFT", 1.0);     // how long it stays (x 30-60 ms)
  shift_ = int(std::lround(knob("PJ_GHARM_SHIFT", 0.0)));
}

double HarmonicsPlayer::ur() {
  return rng_.unit();
}

void HarmonicsPlayer::noteOn(int midi, int velocity) {
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  if (asked_.empty()) gap_ = sinceNote_;
  asked_.push_back({midi, velocity});
  sinceNote_ = 0;
}

void HarmonicsPlayer::noteOff(int midi) {
  for (int s = 0; s < Guitar::kStrings; ++s)
    if (held_[s] && note_on_[s] == midi) { held_[s] = false; return; }
  for (Asked& a : asked_)  // (let go before it was played: struck all the same)
    if (a.midi == midi && !a.gone) { a.gone = true; return; }
  // (A harmonic rings on: the key's release lifts nothing.)
  for (int s = 0; s < Guitar::kStrings; ++s)
    if (note_on_[s] == midi) held_[s] = false;
}

bool HarmonicsPlayer::place(int midi, const bool* taken, int* string, int* fret, int* n) const {
  static const int kOpen[Guitar::kStrings] = {40, 45, 50, 55, 59, 64};
  static const int kUp[5] = {0, 0, 12, 19, 24};  // n-th harmonic: semitones over the stopped note
  const int frets = m_.guitar().frets();
  double best = 1e9;
  for (int s = 0; s < Guitar::kStrings; ++s) {
    if (taken && taken[s]) continue;
    // (A string still sounding: a held note is cut only if nothing else will do; a released one
    // that has rung a while is free.)
    const double busy = held_[s] ? 6.0 : note_on_[s] >= 0 && age_[s] < 0.6 ? 1.0 : 0.0;
    for (int k = 2; k <= 4; ++k) {
      const int f = midi - kOpen[s] - kUp[k];
      if (f < 0 || f > frets) continue;
      double c;
      if (f == 0) c = 0.5 * (k - 2);  // natural: the 12th fret's, the 7th's, the 5th's
      else {
        // Touched: n = 2 anywhere, then n = 3 (past the 21st fret's octave), then n = 4. The
        // left hand near where it is, not too high up the neck (the right hand needs room).
        c = (k == 2 ? 3.5 : k == 3 ? 8.0 : 10.0) + 0.12 * std::fabs(f - hand_) + (f > 12 ? 0.1 * (f - 12) : 0.0);
      }
      // (Where the pickup lies near the harmonic's node, the harmonic is thin: elsewhere if can be.)
      const GuitarSpec& sp = m_.guitar().spec();
      const double len = sp.scale * std::exp2(-f / 12.0);
      c += busy + 8 * std::max(0.0, 0.4 - std::fabs(std::sin(k * M_PI * sp.pickups[sp.select[0]].at[s] / len)));
      if (c < best) { best = c; *string = s; *fret = f; *n = k; }
    }
  }
  return best < 1e8;
}

void HarmonicsPlayer::play() {
  Guitar& g = m_.guitar();
  const GuitarSpec& spec = g.spec();
  std::sort(asked_.begin(), asked_.end(), [](const Asked& a, const Asked& b) { return a.midi < b.midi; });
  while (asked_.size() > size_t(Guitar::kStrings)) {
    notPlayed(asked_[1].midi, "over six notes at once");
    asked_.erase(asked_.begin() + 1);
  }
  bool taken[Guitar::kStrings] = {};
  const size_t count = asked_.size();
  int order = 0;
  for (const Asked& a : asked_) {
    // (Below E3 an octave up; above C8 an octave down. PJ_GHARM_SHIFT: semitones up, as some sets
    // play it: FluidR3's sounds two octaves over the key, 24.)
    int midi = a.midi + shift_;
    if (midi < 52 || midi > 108) compassNote(Compass::kFolded, a.midi, 52 - shift_, 108 - shift_);
    while (midi < 52) midi += 12;
    while (midi > 108) midi -= 12;
    int s = -1, fret = 0, n = 2;
    while (!place(midi, taken, &s, &fret, &n) && midi > 52) midi -= 12;
    if (s < 0) { notPlayed(a.midi, "no string free for it"); continue; }
    taken[s] = true;
    if (fret > 0) hand_ += 0.5 * (fret - hand_);
    const double v = std::clamp(a.velocity, 1, 127) / 127.0;
    const double len = spec.scale * std::exp2(-fret / 12.0);
    // The pick on the harmonic's antinode nearest the bridge (len / 2n; at most 16 cm: over the
    // neck pickup), nowhere near its node; there mode 2n has its node too, and mode n is heard
    // above its octave.
    const double where = std::clamp(len / (2 * n), 0.035, 0.16) * (0.95 + 0.1 * ur());
    // How much of mode n the pick and the pickup give (the selected pickup's place on the
    // stopped string); the player evens the harmonics out by ear: he digs in where they are weak
    // (an open string, the pickup near the node) and goes lightly high up the neck (the shorter
    // the string, the more of the stroke goes into mode n). (Fitted to the levels of all 53
    // notes played alike: about 1 dB a fret, the ear 0.73 of its dB; within 1.5 dB rms.)
    const GuitarSpec::Pickup& pu = spec.pickups[spec.select[0]];
    const double ear = std::fabs(std::sin(n * M_PI * pu.at[s] / len)) * std::fabs(std::sin(n * M_PI * where / len));
    const double weak = 0.967 * fret - 6 - 0.046 * (midi - 76) + 0.73 * 20 * std::log10(std::max(ear, 0.05)) +
                        (n == 3 ? 1.98 : n == 4 ? 4.03 : fret == 0 ? 1.76 : 0.0);
    const double dig = knob("PJ_GHARM_EVEN", 1.0) > 0 ? std::clamp(fastPow(10.0, -weak / 20), 0.12, 2.2) : 1.0;
    // Single notes down and up in turn while they come quickly; a chord one sweep down.
    int way = 1;
    if (count == 1) { pickWay_ = gap_ < 0.3 ? -pickWay_ : 1; way = pickWay_; }
    const double depth = std::min(5e-3, (0.12e-3 + 2.4e-3 * std::pow(v, 1.5)) * dig * (0.7 + 0.6 * std::clamp(dyn_, 0.0, 1.0)) *
                                            (0.93 + 0.14 * ur()) * (way > 0 ? 1.0 : 0.88));
    const double angle = way > 0 ? 0.25 + 0.1 * ur() : M_PI + 0.08 + 0.08 * ur();
    // A rounder stroke than the clean guitar's (the pick pushed over 2-3.5 ms, not 0.6-1.2): on the
    // antinode, the stroke's quick edge would ring the harmonic's 3rd partial as loud as itself.
    const double rise = std::clamp((0.0035 - 0.0015 * v) * knob("PJ_GHARM_RISE", 1.0), 0.0005, 0.004);
    // The fingertip: on the node from the pick to 30-60 ms after; a little off it (+-0.7 mm at
    // the 12th fret, tighter at the 7th and 5th where the node's slope is steeper; PJ_GHARM_PURE=0:
    // uniform scatter as before).
    static const bool kPure = knob("PJ_GHARM_PURE", 1) > 0;
    const double touch = (0.03 + 0.03 * ur()) * lift_;
    const double off = (ur() - 0.5) * 0.0014 * (kPure ? 2.0 / std::max(2, n) : 1.0);
    // A string sounding at another fret is stopped first (the pick comes 4 ms after the asking,
    // always, so the timing stays even).
    if (note_on_[s] >= 0 && fretOf_[s] != fret) g.damp(s, 1500);
    due_.push_back({0.004 + (count > 1 ? order * 0.008 * (0.9 + 0.2 * ur()) : 0.0), s, fret, n, depth, where, angle, rise, touch, off});
    note_on_[s] = a.midi;
    fretOf_[s] = fret;
    nOf_[s] = n;
    held_[s] = !a.gone;
    rested_[s] = false;
    age_[s] = 0;
    if (std::getenv("PJ_GHARM_DEBUG"))
      say(stderr, "harmonic key %d played %d: string %d (the low E 1) fret %d n %d (%s), pick %.0f mm, depth %.2f mm, ear %.3f\n", a.midi, midi, s + 1, fret, n,
                   fret ? "touched" : "natural", where * 1000, depth * 1000, ear);
    ++order;
  }
  hand_ = std::clamp(hand_, 1.0, 14.0);
  asked_.clear();
}

void HarmonicsPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  Guitar& g = m_.guitar();
  if (!asked_.empty()) play();
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    const double dt = m / fs_;
    tick(dt);
    sinceNote_ += dt;
    bool anyHeld = false;
    for (int s = 0; s < Guitar::kStrings; ++s) { age_[s] += dt; anyHeld = anyHeld || held_[s]; }
    // A rest: the hand lies lightly on the strings let go (they fade in a second or so).
    if (!anyHeld && !hold_ && sinceNote_ > 1.5)
      for (int s = 0; s < Guitar::kStrings; ++s)
        if (note_on_[s] >= 0 && !rested_[s]) { g.damp(s, 5); rested_[s] = true; }
    for (size_t j = 0; j < due_.size();) {
      if ((due_[j].in -= dt) <= 0) {
        const Due& d = due_[j];
        g.fret(d.string, d.fret);
        // (PJ_GHARM_PAD 1: the other guitars' harmonic, harmonicGesture: a soft pad pressing most at its middle,
        // rolling off, a pick's edge drawn across, never twice the same; 0: the even 4 mm fingertip and a plain
        // pick, as before 2026-12-04 and as the player's levels were fitted.)
        static const bool kPad = knob("PJ_GHARM_PAD", 0) > 0;
        if (kPad) {
          harmonicGesture(g, d.string, d.fret, d.n, d.depth, d.where, d.angle, d.rise, 1.0, true, rng_);
          due_.erase(due_.begin() + j);
          continue;
        }
        // (PJ_GHARM_PURE: at the 7th (n=3) and 5th (n=4) frets, sin^2(pi/n) is 0.75 and 0.50 of the
        // 12th fret's 1.0, leaving the fundamental half as damped in dB; scaling the touch rate by
        // 1 / sin^2(pi/n) keeps every natural harmonic pure while leaving n=2 untouched.)
        static const bool kPure = knob("PJ_GHARM_PURE", 1) > 0;
        const double sn = std::sin(M_PI / std::max(2, d.n));
        const double r = kPure ? rate_ / std::max(0.1, sn * sn) : rate_;
        g.touch(d.string, d.n, d.touch, r, 0.004, d.off);
        g.pick(d.string, d.depth, d.where, d.angle, d.rise);
        due_.erase(due_.begin() + j);
      } else {
        ++j;
      }
    }
    m_.process(out + i, m);
  }
  blowing_ = !g.asleep() || !due_.empty();
}

}  // namespace pajupilli
