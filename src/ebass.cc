#include "ebass.h"
#include "songclock.h"
#include "compass.h"
#include "heard.h"
#include "director.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "knob.h"
#include "vmath.h"

namespace pajupilli {

bool pickBassInstrument(const Instrument& inst) { return std::strcmp(inst.name, "pick-bass") == 0; }
int slapBassInstrument(const Instrument& inst) {
  return std::strcmp(inst.name, "slap-bass-1") == 0 ? 1 : std::strcmp(inst.name, "slap-bass-2") == 0 ? 2 : 0;
}
// The bassist's choice of how much of the record is the DI (the user: an electric bass is its amp
// and its speaker; in jazz the clean, close DI): the director read the piece as jazz, 80 %; else
// 20 %, the miked 8x10 the sound and the DI only the lowest octave the sealed box loses.
// PJ_BAMP_BLEND sets it.
double bassDiShare() { return knob("PJ_BAMP_BLEND", jazzPiece() ? 0.8 : 0.2); }

// The bassist's channel on the bass stack (the user: the bass player picks it): the pick bass
// outside jazz on channel one, "Bright" (the lows left to the DI, the attack cutting through);
// the fingers, and everything in jazz, on channel two, "Normal" (full range, no tone stack).
// PJ_BAMP_CHANNEL 1 / 2 sets it.
int bassChannel(bool pick) { return int(knob("PJ_BAMP_CHANNEL", pick && !jazzPiece() ? 1 : 2)); }

bool electricBassInstrument(const Instrument& inst) {
  return std::strcmp(inst.name, "electric-bass") == 0 || pickBassInstrument(inst) || slapBassInstrument(inst);
}

namespace {

// The two-pickup bass slapped (research/slap_bass_1.md 5.1-5.2, slap_bass_2.md 5.2): the frets as
// obstacles, the modes to 10 kHz (the slap's 2-8 kHz; 128 reach 10.9 kHz on the open E). The
// action at the 17th fret (PJ_SLAP_ACTION, mm on the E; the others a little lower as set up),
// the relief (PJ_SLAP_RELIEF, mm); PJ_SLAP_FRETS=0: no frets (to hear what they make). GM 38: new
// stainless roundwounds, their partials losing 15 % less (PJ_SLAP2_LOSS1, 0.85 of loss1: the
// research's 0.65 came out brighter than every reference set).
// GM 34 (the finger bass) has its frets (buzzing from v80, 2-6 kHz +17..+34 dB at E1-E3: heard 2026-12-05, "better", on;
// PJ_EBASS_FRETS=0 takes them off); GM 35 (the pick bass) gets them only with PJ_EBASS_FRETS=1.
GuitarSpec bassFor(const Instrument& inst) {
  if (pickBassInstrument(inst)) {
    GuitarSpec g = splitCoilBass();
    if (knob("PJ_EBASS_FRETS", 0) > 0.5) g.fretContact = true;
    return g;
  }
  GuitarSpec g = twoPickupBass();
  const int slap = slapBassInstrument(inst);
  if (!slap) {
    if (knob("PJ_EBASS_FRETS", 1) > 0.5) g.fretContact = true;
    return g;
  }
  g.fretContact = knob("PJ_SLAP_FRETS", 1) > 0.5;
  g.topHz = knob("PJ_SLAP_TOP", 10000);
  const double act = knob("PJ_SLAP_ACTION", 2.4) * 1e-3 / g.action[0];
  for (double& a : g.action) a *= act;
  g.relief = knob("PJ_SLAP_RELIEF", 0.3) * 1e-3;
  g.fretBounce = knob("PJ_SLAP_BOUNCE", 0.6);
  g.lossByFrequency = knob("PJ_SLAP_LOSSHZ", 1) > 0.5;
  g.fretWidth = knob("PJ_SLAP_FRETWIDTH", 0.0);
  if (slap == 2) {
    const double l1 = knob("PJ_SLAP2_LOSS1", 0.85);
    for (int i = 0; i < 4; ++i) g.str[i].loss1 *= l1;
  }
  return g;
}

}  // namespace

bool bassStretch(const BassTuning& t) {
  static const double k = knob("PJ_EBASS_STRETCH", -1);
  return k > 0.5 || (k < 0 && !t.standard());
}

// The swing each player tunes by (src/bassspec.cc bassRetuned): his own v80 stroke, its attack over, read on the model
// (2026-12-04: the first partial 0.5-1.5 s after a v80 stroke, as much over the tuned rest as the stretch of this swing): the
// finger 2.4 mm, the pick 1.0 (a light, quick stroke), the slapping thumb 3.25 (it drives the string onto the frets), the
// fretless's finger 2.3.
double bassTuneMm(const Instrument& inst) {
  if (pickBassInstrument(inst)) return 1.0;
  if (slapBassInstrument(inst)) return knob("PJ_SLAP_TUNEMM", 3.25);  // (over ten strokes' draws: B0, D1, E1 -2.2 .. +5.5 c, the mean +1.6; one stroke sd ~5 c)
  if (std::strcmp(inst.name, "fretless-bass") == 0) return 2.3;
  return 2.4;
}

BassTuning startBassTuning() {
  bool forced;
  return forcedBassTuning(&forced);
}

// The strings as PJ_EBASS_TUNING names them from the start (-inst too; -play's director: setTuning()).
GuitarSpec bassAtStart(const Instrument& inst, const GuitarSpec& spec, BassTuning* tuning) {
  const BassTuning t = startBassTuning();
  if (t.standard() && !bassStretch(t)) return spec;
  *tuning = t;
  return bassRetuned(spec, t, bassStretch(t), bassTuneMm(inst));
}

ElectricBassModel::ElectricBassModel(const Instrument& inst)
    : Tube(inst), g_(inst.fs, bassAtStart(inst, bassFor(inst), &tuning_)) {
  // The DI: the coils (two in parallel: half the inductance and resistance, twice the
  // capacitance) with the cable's 700 pF and the pots in parallel with the input's 1 MOhm:
  // H(s) = 1 / (L C s^2 + (L / Rl + R C) s + 1 + R / Rl), bilinear, warped at its resonance.
  const bool pick = pickBassInstrument(inst);
  const GuitarSpec& s = g_.spec();
  const GuitarSpec::Pickup& p = s.pickups[s.select[0]];
  const int n = s.select[1] >= 0 ? 2 : 1;
  double coilC = p.C * n, pots = s.pots;
  if (pick) {
    // The P's tone (PJ_PBASS_TONE: 1 open, 0 closed): the 250 k audio-taper pot in series with
    // 0.047 uF across the coil, beside the 250 k volume. As a resistance and a capacitance in
    // parallel, taken at 1.2 kHz (exact closed and open; between, near the coil's resonance
    // where it matters [E]).
    const double t = std::clamp(knob("PJ_PBASS_TONE", 1.0), 0.0, 1.0);
    const double rs = 250e3 * (fastPow(10.0, 2 * t) - 1) / 99, ct = 0.047e-6, w = 2 * M_PI * 1200;
    const double x = w * ct * rs, gp = w * ct * x / (1 + x * x);
    pots = 1 / (1 / 250e3 + gp);
    coilC += ct / (1 + x * x);
  }
  // GM 38's active J (research/slap_bass_2.md 2.3): a buffer at the coils; only the coils' own
  // capacitance and the wiring's load them (~200 pF in all: the resonance from 4.4 kHz to ~8.8);
  // then its two shelves (PJ_SLAP2_TREBLE dB at 4 kHz, PJ_SLAP2_BASS
  // dB at 50 Hz). GM 37 passive, its shelves 0 unless asked (PJ_SLAP_TREBLE, PJ_SLAP_BASS: the
  // Bartolini-like smile).
  const int slap = slapBassInstrument(inst);
  const bool active = slap == 2 && knob("PJ_SLAP2_ACTIVE", 1) > 0.5;
  // (The two 250 k volumes stay in front of the buffer; the passive tone is gone: 125 k across
  // the coils, so the resonance is broad, Q ~1, not a 12 dB peak.)
  if (active) pots = knob("PJ_SLAP2_POTS", 125e3);
  const double cable = active ? knob("PJ_SLAP2_WIRING", 20e-12) : knob("PJ_EBASS_CABLE", 700e-12);
  if (slap) {
    const double tre = slap == 2 ? knob("PJ_SLAP2_TREBLE", 4) : knob("PJ_SLAP_TREBLE", 0);
    const double bas = slap == 2 ? knob("PJ_SLAP2_BASS", 4) : knob("PJ_SLAP_BASS", 0);
    // (RBJ shelves, S = 1.)
    auto shelf = [&](Shelf& b, double f, double db, bool high) {
      const double A = fastPow(10.0, db / 40), w = 2 * M_PI * f / inst.fs, cw = std::cos(w), al = std::sin(w) / 2 * std::sqrt(2.0);
      const double sA = 2 * std::sqrt(A) * al;
      double b0, b1, b2, a0, a1, a2;
      if (high) {
        b0 = A * ((A + 1) + (A - 1) * cw + sA); b1 = -2 * A * ((A - 1) + (A + 1) * cw); b2 = A * ((A + 1) + (A - 1) * cw - sA);
        a0 = (A + 1) - (A - 1) * cw + sA; a1 = 2 * ((A - 1) - (A + 1) * cw); a2 = (A + 1) - (A - 1) * cw - sA;
      } else {
        b0 = A * ((A + 1) - (A - 1) * cw + sA); b1 = 2 * A * ((A - 1) - (A + 1) * cw); b2 = A * ((A + 1) - (A - 1) * cw - sA);
        a0 = (A + 1) + (A - 1) * cw + sA; a1 = -2 * ((A - 1) + (A + 1) * cw); a2 = (A + 1) + (A - 1) * cw - sA;
      }
      b.b0 = b0 / a0; b.b1 = b1 / a0; b.b2 = b2 / a0; b.a1 = a1 / a0; b.a2 = a2 / a0;
    };
    shelf(shelf_[0], 50, bas, false);
    shelf(shelf_[1], 4000, tre, true);
    shelves_ = tre != 0 || bas != 0;
  }
  const double L = p.L / n, R = p.R / n, C = coilC + cable;
  const double Rl = 1 / (1 / pots + 1 / 1e6);
  const double A = L * C, Bq = L / Rl + R * C, D = 1 + R / Rl;
  const double w0 = 1 / std::sqrt(A), c = w0 / std::tan(std::min(w0 / (2 * inst.fs), 1.5));
  const double a0 = A * c * c + Bq * c + D;
  b0_ = 1 / a0;
  b1_ = 2 / a0;
  b2_ = 1 / a0;
  a1_ = (-2 * A * c * c + 2 * D) / a0;
  a2_ = (A * c * c - Bq * c + D) / a0;
  out_ = knob("PJ_EBASS_OUT", 1.0);
  // The amp and the studio after it (unless PJ_EBASS_DI): told the same coils, pots and cable.
  // GM 34 and 35 the bass stack and its 8x10 with the DI (an optical compressor; a FET one); the
  // slap basses a solid-state head and a 4x10. The DI's share the bassist's (bassDiShare).
  if (knob("PJ_EBASS_DI", 0) > 0) return;
  GuitarAmp::Preset ap = pick ? GuitarAmp::bassStack() : slap == 1 ? GuitarAmp::slapDi() : slap == 2 ? GuitarAmp::slapSquash() : GuitarAmp::fingerStack();
  if (!slap) ap = GuitarAmp::svtChannel(ap, bassChannel(pick));
  // (PJ_SLAP_RIG=1, OrchestraReview Guitars #1: keep slapDi's 75 % and slapSquash's 80 % DI share
  // instead of overwriting them with bassDiShare()'s non-jazz 20 %; 0: overwrite as before.)
  static const bool kSlapRig = knob("PJ_SLAP_RIG", 1) > 0;
  // (PJ_BAMP_BLEND set by hand: that share on every bass.)
  if (!slap || !kSlapRig) ap.blend = bassDiShare();
  else ap.blend = knob("PJ_BAMP_BLEND", ap.blend);
  amp_.reset(new GuitarAmp(inst.fs, ap));
  amp_->connect({L, R, coilC, pots}, cable);
}

void ElectricBassModel::seedVoice(unsigned s) {
  voice_ = s;
  g_.seedVoice(s);
  if (amp_) amp_->seedVoice(s);
}

void ElectricBassModel::setTuning(const BassTuning& t) {
  if (t == tuning_) return;
  tuning_ = t;
  g_ = Guitar(instrument().fs, bassRetuned(bassFor(instrument()), t, bassStretch(t), bassTuneMm(instrument())));
  g_.seedVoice(voice_);
  nanSeen_ = 0;
}

void ElectricBassModel::resetAir() {
  Tube::resetAir();
  g_.reset();
  z1_ = z2_ = 0;
  for (Shelf& b : shelf_) b.z1 = b.z2 = 0;
  if (amp_) amp_->reset();
  last_ = 0;
}

// The strings' sample: the tests' kick (testDrive) goes into them; a non-finite state they caught
// and cleared clears the rest too (the amp, the filters), counted as a reset.
float ElectricBassModel::strings() {
  if (testDp_ != 0) { g_.kick(float(testDp_)); testDp_ = 0; }
  const float x = g_.sample();
  if (__builtin_expect(g_.nanResets() != nanSeen_, 0)) {
    nanSeen_ = g_.nanResets();
    resetAir();
    ++resets_;
  }
  return x;
}

float ElectricBassModel::sample() {
  double x = strings();
  if (shelves_) x = shelf_[1].run(shelf_[0].run(x));
  double out;
  if (amp_) {
    out = amp_->process(float(x)) * out_;
  } else {
    const double y = b0_ * x + z1_;
    z1_ = b1_ * x - a1_ * y + z2_;
    z2_ = b2_ * x - a2_ * y;
    out = y * out_;
  }
  // (PJ_EBASS_HEADROOM=1, OrchestraReview Guitars #6: transparent C^1 odd-symmetric soft-knee
  // peak guard above 0.78 (-2.2 dBFS, exact identity below so pp..f and v80 calibration stay
  // bit-identical) keeping single dry v110-v127 electric-bass peaks under 1.0; 0: raw.)
  static const bool kHeadroom = knob("PJ_EBASS_HEADROOM", 1) > 0;
  if (kHeadroom) {
    const double ax = std::fabs(out);
    if (ax > 0.78) out = std::copysign(0.78 + 0.18 * std::tanh((ax - 0.78) / 0.18), out);
  }
  last_ = float(out);
  return finish(last_);
}

BassLinePlayer::BassLinePlayer(ElectricBassModel& m) : Performer(m), m_(m) {
  tuneHand(m.tuning());
  // (The strings not being played are kept muted: the plucking hand's thumb lies on the lower
  // ones, the fretting hand's fingers on the higher. A plucked string is let free.)
  for (int s = 0; s < n_; ++s) m.bass().damp(s, 40);
  wheelOn_ = knob("PJ_EBASS_WHEELVIB", 1);
  wheelPeak_ = knob("PJ_EBASS_WHEELVIBC", 30);
}

// A note struck with the wheel up: this note's vibrato, the player's own each time (4.2-5.2 Hz; in from 0.24-0.38 s).
void BassLinePlayer::wheelNote() {
  static const bool kMod = knob("PJ_EBASS_MODWHEEL", 1) > 0;
  const double wheel = std::max(modWheel_, kMod ? flutter_ : 0.0);
  if (wheelOn_ <= 0 || wheel <= 0) return;
  wheelRate_ = 4.2 + vibRng_.unit();
  wheelFrom_ = 0.24 + 0.14 * vibRng_.unit();
}

// The bend (c) the wheel's vibrato adds to the sounding fretted note: from the note up and back,
// 0 .. wheelPeak_ x the wheel (30 c at the top: a fretted bass's sideways push; the double bass's
// rolling finger goes +-23 c). In over 0.3 s once the note has sounded a while, out over ~30 ms when
// the next note comes or the key is let go; the wheel's steps (a file's CC 1) smoothed over 60 ms.
// The wheel is turned on regardless, so a note's vibrato goes on from where the hand was.
double BassLinePlayer::wheelVibCents(double dt) {
  static const bool kMod = knob("PJ_EBASS_MODWHEEL", 1) > 0;
  const double wheel = std::max(modWheel_, kMod ? flutter_ : 0.0);
  const double want = wheelOn_ > 0 ? std::clamp(wheel, 0.0, 1.0) : 0.0;
  if (want <= 0 && wheelDepth_ <= 0) return 0.0;
  wheelDepth_ += (want - wheelDepth_) * (1 - std::exp(-dt / 0.06));
  const double tv = sinceNote_ - wheelFrom_;
  const double x = std::clamp(tv / 0.3, 0.0, 1.0);
  const double target = last_ >= 0 && held_[last_] ? x * x * (3 - 2 * x) : 0.0;
  wheelEnv_ += (target - wheelEnv_) * (target < wheelEnv_ ? 1 - std::exp(-dt / 0.03) : 1.0);
  wheel_.turn(dt, wheelRate_);
  if (want <= 0 && wheelDepth_ < 1e-4) { wheelDepth_ = 0; wheelEnv_ = 0; }
  return wheelPeak_ * wheelDepth_ * wheelEnv_ * 0.5 * (1 - wheel_.re());
}

void BassLinePlayer::tuneHand(const BassTuning& t) {
  n_ = t.strings;
  low_ = t.low();
  for (int s = 0; s < kStrings; ++s) open_[s] = s < n_ ? t.open[s] : 0;
}

void BassLinePlayer::setBassTuning(const BassTuning& t) {
  if (t == m_.tuning()) return;
  m_.setTuning(t);
  tuneHand(t);
  for (int s = 0; s < kStrings; ++s) {
    held_[s] = joins_[s] = false;
    ring_[s] = 0;
    glide_[s] = Glide();
    noteOn_[s] = -1;
  }
  last_ = -1;
  lastFret_ = 0;
  for (int s = 0; s < n_; ++s) m_.bass().damp(s, 40);
  retuned();
}

double BassLinePlayer::ur() {
  return rng_.unit();
}

// The key's row (dB, voiceKey) as how much harder or softer the hand pulls that key: the pull x 10^(dB / (20 slope)),
// slope the level's growth per dB of pull at this velocity (through the amplifier: slope[] at v40, v80, v112;
// measured again 2026-12-20 over keys 28 .. 60: 0.90 / 0.40 / 0.36 with the DI's share at 20 %, 0.89 / 0.39 / 0.39 at jazz's
// 80 %, the DI alone 1.04 / 0.88 / 0.93: one table does for the mixes, and a bare DI is corrected up to twice too much when loud); at most
// PJ_EBASS_KEYFORCE_DB (3 dB) either way: a hand digging in, not a fader (6: the finger bass at v112 evener, 0.35
// against 0.54 dB rms from the row, but its spectrum's centre moved 632 c rms from key to key against 448).
double BassLinePlayer::keyPull(double keyDb, int velocity, const double slope[3]) {
  if (keyDb == 0) return 1;
  static const double kMax = knob("PJ_EBASS_KEYFORCE_DB", 3);
  const double v = std::clamp(double(velocity), 40.0, 112.0);
  const double s = v <= 80 ? slope[0] + (slope[1] - slope[0]) * (v - 40) / 40 : slope[1] + (slope[2] - slope[1]) * (v - 80) / 32;
  return std::pow(10.0, std::clamp(keyDb / std::max(0.2, s), -kMax, kMax) / 20);
}

bool BassLinePlayer::voicesKeys() const {
  static const bool kOn = knob("PJ_EBASS_KEYFORCE", 1) > 0;
  return kOn;
}

void BassLinePlayer::noteOn(int midi, int velocity) {
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  const double keyDb = keyFor_ == midi ? keyDb_ : 0.0;
  keyFor_ = -1;
  asked_.push_back({midi, velocity, takeStroke(), keyDb});
}

void BassLinePlayer::setHold(bool h) {
  hold_ = h;
  if (h) return;
  for (int s = 0; s < n_; ++s)
    if (!held_[s]) m_.bass().damp(s, offDamp_);
}

void BassLinePlayer::noteOff(int midi) {
  // (the key sounding first: struck again before its release came, the release is the old stroke's. Then one that came in
  // this very moment and is not struck yet: struck, and stopped at once. Until 2026-12-20 that one was dropped, so a tap
  // was silent and a key struck again went on in its old stroke)
  bool sounding = false;
  for (int s = 0; s < n_; ++s) sounding |= noteOn_[s] == midi && held_[s];
  if (!sounding)
    for (Asked& a : asked_)
      if (a.midi == midi && !a.off) { a.off = true; return; }
  for (int s = 0; s < n_; ++s)
    if (noteOn_[s] == midi && held_[s]) {
      if (joins_[s] && !hold_) { if (ring_[s] <= 0) ring_[s] = 0.35; continue; }  // (it sounds on into the next)
      held_[s] = false;
      // (The fretting hand lifts and the plucking hand lies on the string: stopped.)
      if (!hold_) m_.bass().damp(s, offDamp_);
    }
}

const BassOrn* BassLinePlayer::ornNow(int key) {
  const SongClock& clk = SongClock::get();
  if (orns_.empty() || !clk.playing) return nullptr;
  const double now = clk.now;
  if (ornAt_ >= orns_.size() || (ornAt_ > 0 && orns_[ornAt_ - 1].t >= now - 0.05)) ornAt_ = 0;  // (the clock gone back)
  while (ornAt_ < orns_.size() && orns_[ornAt_].t < now - 0.05) ++ornAt_;
  const BassOrn* best = nullptr;
  for (std::size_t i = ornAt_; i < orns_.size() && orns_[i].t <= now + 0.05; ++i)
    if (orns_[i].key == key && (!best || std::fabs(orns_[i].t - now) < std::fabs(best->t - now))) best = &orns_[i];
  return best;
}

void BassLinePlayer::play() {
  Guitar& g = m_.bass();
  const int* kOpen = open_;
  const int top = kOpen[n_ - 1] + g.frets();
  std::sort(asked_.begin(), asked_.end(), [](const Asked& a, const Asked& b) { return a.midi < b.midi; });
  if (asked_.size() > size_t(n_)) asked_.erase(asked_.begin(), asked_.end() - n_);
  begin(int(asked_.size()));
  bool taken[kStrings] = {};
  int minString = 0, left = int(asked_.size());
  int tapped[kStrings];
  int taps = 0;
  if (std::fabs(roll_) > 0.02) bentAt_ = clock_;
  const bool bends = clock_ - bentAt_ < 4;  // (the file bends its notes: a string a finger can push, rather than an open one)
  for (const Asked& a : asked_) {
    --left;
    int midi = a.midi;
    if (midi < kOpen[0] || midi > top) compassNote(Compass::kFolded, midi, kOpen[0], top);
    while (midi < kOpen[0]) midi += 12;
    while (midi > top) midi -= 12;
    // The string: free, near the hand, low on the neck, an open string welcome.
    int best = -1;
    double cost = 1e9;
    // (of a double stop's, one that leaves a string above for each note still to come; if there is none, any)
    for (int pass = 0; pass < 2 && best < 0; ++pass)
    for (int s = minString; s < n_ - (pass ? 0 : left); ++s) {
      const int fret = midi - kOpen[s];
      if (fret < 0 || fret > g.frets() || taken[s]) continue;
      double c = fret == 0 ? (bends ? 3.0 : -0.3) : std::fabs(fret - hand_) + 0.12 * fret;
      if (fret > 0 && std::fabs(fret - hand_) > 4) c += 2.5;
      if (held_[s]) c += 6;
      c += this->cost(s, fret, a);
      if (c < cost) { cost = c; best = s; }
    }
    // The plan's string (src/bassplan.h); the left hand alone where that still sounds the note before.
    const BassStroke& p = a.plan;
    bool join = false;
    if (p.string >= 0 && !ownSlurs() && asked_.size() == 1 && midi == a.midi && midi >= kOpen[p.string] && midi - kOpen[p.string] <= g.frets()) {
      best = p.string;
      join = (p.how == BassStroke::kSlur || p.how == BassStroke::kSlide) && last_ == best && held_[best] && joins_[best] && midi - kOpen[best] != lastFret_;
    }
    // (a planned slur of a jazz or blues line: on the string that sounds, or it is no slur. PJ_EBASS_SLURSTRING 0: where the
    // hand's rule put it, mostly plucked on another, as before)
    static const bool kSlurString = knob("PJ_EBASS_SLURSTRING", 1) > 0;
    const BassOrn* orn = asked_.size() == 1 ? ornNow(a.midi) : nullptr;  // (a planned ornament, a line's note only)
    if (const int f = last_ >= 0 ? midi - kOpen[last_] : -1; kSlurString && !join && orn && orn->kind == BassOrn::kSlur && f >= 0 && f <= g.frets() &&
        held_[last_] && lastFret_ >= 0 && f != lastFret_ && std::abs(f - lastFret_) <= 2 && sinceNote_ < 0.6)
      best = last_;
    if (best < 0) {
      if (++unplayed_ == 1) say(stderr, "%s: key %d not played: no string free for it beside the notes it came with\n", inst_.name, a.midi);
      continue;
    }
    const int fret = midi - kOpen[best];
    if (a.off) tapped[taps++] = best;
    taken[best] = true;
    minString = best + 1;
    // A bass line is one voice: a new note on another string stops the last one, even if its
    // key is still down (MIDI's legato overlaps), unless they came together (a double stop).
    if (!ringOn_ && last_ >= 0 && last_ != best && !hold_ && sinceNote_ > 0.03) {
      g.damp(last_, 40);
      held_[last_] = false;
    }
    for (int s = 0; s < n_; ++s) {
      if (ring_[s] > 0 && s != best) { g.damp(s, 40); held_[s] = false; }
      ring_[s] = 0;
    }
    if (glide_[best].on) g.rub(best, 0, 0);  // (a slide cut short: the finger off the winding)
    glide_[best].on = false;
    moves_.clear();
    if (orn && orn->kind == BassOrn::kSlur && last_ == best && lastFret_ >= 0 && std::abs(fret - lastFret_) <= 2 && sinceNote_ < 0.6) {
      // The left hand alone: the fret changed under the ringing string, a light tug of the finger.
      // (as the plan's joins, slur(), since 2026-12-20: until then a stroke at 0.2 m from the saddle, 60 % of a finger's,
      // some four times the slurs the owner had approved. PJ_EBASS_ORNSLUR=0: so)
      static const bool kOrnSlur = knob("PJ_EBASS_ORNSLUR", 1) > 0;
      if (kOrnSlur && fret != lastFret_) slur(best, lastFret_, fret, std::clamp(a.velocity, 1, 127) / 127.0);
      else g.fret(best, fret);
      if (!kOrnSlur) g.pluckPad(best, (0.4e-3 + 4.6e-3 * fastPow(std::clamp(a.velocity, 1, 127) / 127.0, 1.4)) * (fret > lastFret_ ? 0.6 : 0.65), 0.2, 0.4, 0.008, 0.003, 0.0012);
      noteOn_[best] = a.midi;
      held_[best] = true;
      last_ = best;
      lastFret_ = fret;
      touched(a.midi, best, fret, kOpen, n_, 0, BassTouch::kSlur);
      continue;
    }
    if (orn && orn->kind == BassOrn::kGrace && fret + orn->from >= 0 && fret > 0) {
      strike(best, fret + orn->from, a);
      moves_.push_back({orn->wait, best, fret});
    } else if (join && p.how == BassStroke::kSlide && lastFret_ > 0 && fret > 0) {
      glide_[best] = {true, false, double(lastFret_), double(fret), std::max(0.01, p.secs), 0, -1e9, 0};
    } else if (join) {
      slur(best, lastFret_, fret, std::clamp(a.velocity, 1, 127) / 127.0);
    } else if (p.how == BassStroke::kScoop && (best == p.string || ownSlurs()) && fret + p.from >= 1) {
      strike(best, int(fret + p.from), a);
      glide_[best] = {true, p.hammer, fret + p.from, double(fret), std::max(0.01, p.secs), p.hammer ? -p.secs : -0.004, -1e9, std::clamp(a.velocity, 1, 127) / 127.0};
    } else {
      strike(best, fret, a);
      // (a fall at a phrase's end: the finger drawn down the string, let go as the key is. Until 2026-12-20 planned,
      // counted and not played here. PJ_EBASS_FALL=0: so)
      static const bool kFalls = knob("PJ_EBASS_FALL", 1) > 0;
      if (kFalls && orn && orn->kind == BassOrn::kFall && fret > 0 && fret + orn->from >= 1 && orn->at > 0.1)
        glide_[best] = {true, false, double(fret), double(fret + orn->from), std::max(0.03, double(orn->secs)), -orn->at, -1e9, 0};
      if (orn && orn->kind == BassOrn::kHiccup && fret > 0 && fret + orn->from <= g.frets()) {
        moves_.push_back({orn->wait, best, fret + orn->from});
        moves_.push_back({orn->wait + 0.055, best, fret});
      }
    }
    touched(a.midi, best, fret, kOpen, n_, 0, join ? (p.how == BassStroke::kSlide ? BassTouch::kSlide : BassTouch::kSlur) : touchKind(best));
    for (int s = 0; s < n_; ++s) joins_[s] = s == best && p.joins && (best == p.string || ownSlurs());
    noteOn_[best] = a.midi;
    held_[best] = true;
    last_ = best;
    lastFret_ = fret;
    if (fret > 0) hand_ += 0.5 * (fret - 1 - hand_);
    hand_ = std::clamp(hand_, 1.0, 14.0);
  }
  for (int i = 0; i < taps; ++i) ring_[tapped[i]] = 0.03;  // (let go as it was struck: heard, and stopped)
  asked_.clear();
  sinceNote_ = 0;
  wheelNote();
}

void BassLinePlayer::slur(int s, int from, int fret, double v) {
  Guitar& g = m_.bass();
  static const double kHammer = knob("PJ_EBASS_HAMMER", 1), kPull = knob("PJ_EBASS_PULL", 1);
  const double L = g.spec().scale, x = std::fabs(L * (std::exp2(-from / 12.0) - std::exp2(-fret / 12.0))), d = 0.7 + 0.6 * std::clamp(dyn_, 0.0, 1.0);
  g.fret(s, fret);
  if (fret > from)  // (the fingertip coming down behind its fret: a light, quick push towards the board)
    g.pick(s, kHammer * (0.12e-3 + 0.5e-3 * v) * d, std::clamp(x, 0.02, 0.05), 1.2, 0.004, 0.010, 0.0012, 25);
  else  // (the finger leaving its fret draws the string aside)
    g.pick(s, kPull * (0.15e-3 + 0.65e-3 * v) * d, std::clamp(x, 0.02, 0.05), 0.2, 0.006, 0.008, 0.0009, 25);
}

void BassLinePlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  Guitar& g = m_.bass();
  if (!asked_.empty()) play();
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    sinceNote_ += m / fs_;
    clock_ += m / fs_;
    if (!moves_.empty()) {
      for (Move& mv : moves_) mv.in -= m / fs_;
      while (!moves_.empty() && moves_.front().in <= 0) {
        const Move mv = moves_.front();
        moves_.erase(moves_.begin());
        if (mv.s >= 0 && held_[mv.s]) g.fret(mv.s, mv.fret);
      }
    }
    for (int s = 0; s < n_; ++s) {
      if (ring_[s] > 0 && (ring_[s] -= m / fs_) <= 0) {  // (the join did not come)
        held_[s] = joins_[s] = false;
        if (!hold_) g.damp(s, offDamp_);
      }
      Glide& q = glide_[s];
      if (!q.on || (q.t += m / fs_) <= 0) continue;
      if (q.hammer) {
        slur(s, int(q.from), int(q.to), 0.6 * q.v);
        q.on = false;
        continue;
      }
      // (The finger over the frets, resting a little on each.)
      const double x = std::min(1.0, q.t / q.secs), at = q.from + (q.to - q.from) * x * x * (3 - 2 * x), f = std::floor(at);
      const double step = std::clamp((at - f - 0.25) / 0.5, 0.0, 1.0);
      if (q.last > -1e8 && std::lround(at) != std::lround(q.last)) g.crown(s, 0.03, 0.008);
      // Roundwound finger-on-winding slide squeak on fretted electric/pick basses (PJ_EBASS_SLIDESQUEAK=1).
      static const bool kSlideSqueak = knob("PJ_EBASS_SLIDESQUEAK", 1) > 0;
      const bool flats = pickBassInstrument(m_.instrument()) && knob("PJ_PBASS_FLATS", 0) > 0.5;
      if (kSlideSqueak && !flats && q.last > -1e8) {
        const double scale = g.spec().scale;
        const double posNow = scale * (1.0 - std::exp2(-at / 12.0));
        const double posPrev = scale * (1.0 - std::exp2(-q.last / 12.0));
        const double vSlide = std::fabs(posNow - posPrev) * (fs_ / m);
        if (x < 1 && vSlide > 0.03)
          g.rub(s, vSlide / bassWindingPitch(pos(s)), 1.1 * std::sqrt(std::min(vSlide, 2.0) / 0.5));
        else
          g.rub(s, 0, 0);
      }
      q.last = at;
      g.stop(s, x >= 1 ? q.to : f + step * step * (3 - 2 * step));
      if (x >= 1) {
        if (kSlideSqueak && !flats) g.rub(s, 0, 0);
        q.on = false;
      }
    }
    // Pitch bend: the last note's string pushed (up to two semitones); the mod wheel's vibrato on it, a fretted note only. (An
    // open string is bent too where the file bends it, though no finger is on it: the file's pitch comes first. Until
    // 2026-12-20 it stayed at its own.)
    const double wv = wheelVibCents(m / fs_);
    // (every string, a double stop's lower one too; the vibrato on each held fretted one. PJ_EBASS_BENDALL 0: the last
    // struck alone, as before)
    static const bool kAll = knob("PJ_EBASS_BENDALL", 1) > 0;
    if (kAll)
      for (int s = 0; s < n_; ++s) g.bend(s, 200 * roll_ + ((s == last_ ? lastFret_ > 0 : held_[s] && pos(s) >= 1) ? wv : 0.0));
    else if (last_ >= 0) g.bend(last_, 200 * roll_ + (lastFret_ > 0 ? wv : 0.0));
    m_.process(out + i, m);
  }
  blowing_ = !g.asleep();
}

void ElectricBassPlayer::strike(int s, int fret, const Asked& a) {
  Guitar& g = m_.bass();
  // The fingers: index and middle in turn while notes come quickly; the middle a little
  // longer (deeper, a few mm further along); each stroke its own.
  const bool quick = sinceNote_ < 0.4;
  finger_ = quick ? 1 - finger_ : 0;
  const double v = std::clamp(a.velocity, 1, 127) / 127.0;
  static const double kDepthX = knob("PJ_EBASS_DEPTHX", 1);  // (measurement: every pull x this)
  // (the key's row as the pull's strength: the level through the amp per dB of pull, measured 2026-12-05 over E1-C4,
  // dry, PJ_EBASS_DEPTHX 0.79 / 1.26: 1.0 at v40, 0.50 at v80, 0.40 at v112: the stack and the compressor take it)
  static const double kSlope[3] = {1.0, 0.50, 0.40};
  const double depth = kDepthX * keyPull(a.keyDb, a.velocity, kSlope) * (0.4e-3 + 4.6e-3 * fastPow(v, 1.4)) * (0.7 + 0.6 * std::clamp(dyn_, 0.0, 1.0)) *
                       (finger_ ? 1.06 : 1.0) * (0.93 + 0.14 * ur());
  const double from = std::clamp(0.10 * std::exp2(1 - brightness_) * (1.05 - 0.15 * v) + (finger_ ? 0.006 : 0.0) +
                                     0.008 * (ur() - 0.5),
                                 0.04, 0.3);
  // A rest stroke: along the body and a little into it (the finger ends on the next string).
  const double angle = 0.35 + 0.15 * ur();
  plucked(s, finger_ ? PluckTouch::kMiddle : PluckTouch::kIndex, -1);
  g.fret(s, fret);
  // A hard stroke: the string snaps off the fingertip's firm edge (a fraction of a ms) instead
  // of rolling off the soft pad (more than one): the attack's growl and click.
  static const double snap = knob("PJ_EBASS_SNAP", 0.4);  // (read once: not a getenv per stroke)
  g.pluckPad(s, depth, from, angle, 0.010, 0.002 + 0.002 * (1 - v) - 0.0008 * snap * v * v * v,
             0.0008 + 0.0006 * (1 - v) - 0.0005 * snap * v * v * v * v);
}

PickBassPlayer::PickBassPlayer(ElectricBassModel& m) : BassLinePlayer(m) {
  downOnly_ = knob("PJ_PICK_DOWN", 0) > 0.5;
  place_ = knob("PJ_PICK_PLACE", 0.10);
  // The pick (research/pick_bass.md 4.1, 9.2b [E]): a cantilever, its tip's stiffness as its
  // thickness cubed or so (0.6 mm ~2 kN/m, 1.0 ~6, 1.5 ~20); a thin one lets the string past
  // more slowly.
  const double mm = std::clamp(knob("PJ_PICK_MM", 1.0), 0.4, 3.0);
  kp_ = std::clamp(6000 * fastPow(mm, 2.6), 1500.0, 40000.0);
  slip_ = std::clamp(0.00015 * fastPow(mm, -1.36), 0.00008, 0.0005);
  mute_ = std::clamp(knob("PJ_PICK_MUTE", 0), 0.0, 1.0);
  felt_ = knob("PJ_PICK_FELT", 0) > 0.5 ? knob("PJ_PICK_FELTDEPTH", 2.0) : 0;
  ringOn_ = knob("PJ_PICK_CHORDS", 0) > 0.5;
  upGain_ = knob("PJ_PICK_UP", 1.25);  // (2026-12-04: 1.45 had come to 1.3 dB over 80 strokes; 1.25: 2.3)
  pushPp_ = knob("PJ_PICK_PUSHPP", 0.012);
  pushFf_ = knob("PJ_PICK_PUSHFF", 0.003);
  velExp_ = knob("PJ_PICK_VELEXP", 1.8);
  // (The felt lies under all four strings, near the saddle, always.)
  if (felt_ > 0)
    for (int s = 0; s < n_; ++s) m.bass().mute(s, felt_, 0.010);
}

void PickBassPlayer::retuned() {
  if (felt_ > 0)
    for (int s = 0; s < n_; ++s) m_.bass().mute(s, felt_, 0.010);
}

void PickBassPlayer::begin(int /*count*/) {
  // One stroke for what comes together (a double stop is one sweep): down; up after a down when
  // the notes come within 0.3 s (alternate picking), unless downstrokes only.
  // In a file, by the beat: in a line with sixteenths down on the eighths and up between them, in one of eighths up on
  // the offbeat ones, so a gallop's down strokes stay on the beat. Off that grid (triplets, swing), and live, in turn.
  // PJ_PICK_BYBEAT 0: in turn always, as before.
  static const bool kByBeat = knob("PJ_PICK_BYBEAT", 1) > 0;
  const SongClock& clk = SongClock::get();
  bool up = !up_;
  if (kByBeat && clk.playing && clk.valid && std::isfinite(clk.beat)) {
    const double q = clk.beat * 4, near16 = std::round(q);
    if (std::fabs(q - near16) < 0.4) {
      const long i = std::lround(near16);
      if (i & 1) sixteenthAt_ = clk.beat;
      const bool sixteenths = clk.beat >= sixteenthAt_ && clk.beat - sixteenthAt_ < 2;
      if (std::fabs(q - near16) < 0.2) up = sixteenths ? i & 1 : (i / 2) & 1;
    }
  }
  up_ = !downOnly_ && up && sinceNote_ < 0.3;
}

void PickBassPlayer::strike(int s, int fret, const Asked& a) {
  Guitar& g = m_.bass();
  const double v = std::clamp(a.velocity, 1, 127) / 127.0;
  // How far the hand carries the tip: 0.2-3.4 mm (a soft stroke hardly moves the string, a hard
  // one as far as a heavy pick holds it: v40 0.6, v80 1.6, v120 3.1). The up stroke lifts the
  // string a little out of the body, and the pickup hears less of it: the player digs ~25 % deeper
  // (PJ_PICK_UP), and it still comes out 2-3 dB weaker (2026-12-03: at 30 % it had come to 3.2 dB; 2026-12-04: at 45 % to 1.3, now 25 %: 2.3). Each stroke its own (+-7 %).
  static const double kDepthX = knob("PJ_EBASS_DEPTHX", 1);  // (measurement: every pull x this)
  // (the key's row as the pull's strength: level per dB of pull measured as the finger bass's: 1.05 at v40, 0.99 at
  // v80, 0.82 at v112)
  static const double kSlope[3] = {1.05, 0.99, 0.82};
  const double depth = kDepthX * keyPull(a.keyDb, a.velocity, kSlope) * (0.2e-3 + 3.2e-3 * fastPow(v, velExp_)) * (0.7 + 0.6 * std::clamp(dyn_, 0.0, 1.0)) *
                       (up_ ? upGain_ : 1.0) * (0.93 + 0.14 * ur());
  // How quickly: a hard stroke is a fast one (12 ms at pp, 3 at ff, +-20 %); and the string
  // runs off the tip the faster, the faster the hand goes (the slip as the square root of the
  // hand's speed against 0.3 m/s [E]: 0.3 ms at pp, under 0.1 at ff with a 1 mm pick).
  const double push = (pushPp_ + (pushFf_ - pushPp_) * v) * (0.8 + 0.4 * ur());
  const double speed = std::max(depth, 1e-4) / push;
  const double slip = slip_ * std::sqrt(0.3 / speed);
  // Where: 10 cm from the saddle, over the pickup's bridge end (+-6 mm a stroke; PJ_PBASS_AIR=1 shifts
  // slightly closer to the bridge on harder pick strokes for monotonic velocity brightness).
  static const bool kPbassAir = knob("PJ_PBASS_AIR", 1) > 0;
  const double velShift = kPbassAir ? (1.04 - 0.08 * v) : 1.0;
  const double from = std::clamp(place_ * std::exp2(1 - brightness_) * velShift + 0.012 * (ur() - 0.5), 0.03, 0.3);
  // Down along the body and a little into it; up along it and a little out (+-0.05 rad).
  const double angle = (up_ ? M_PI + 0.18 : 0.25) + 0.1 * (ur() - 0.5);
  // The palm on the string near the saddle (lifted a little on accents), or the felt.
  double palm = felt_;
  if (mute_ > 0) palm = std::max(palm, 8 * mute_ * (1 - 0.4 * v * v));
  plucked(s, PluckTouch::kPick, up_ ? -1 : 1);
  g.fret(s, fret);
  g.mute(s, palm, mute_ > 0 ? 0.012 : 0.010);
  g.pickContact(s, depth, from, angle, push, slip, kp_, 0.0015);
}

SlapBassPlayer::SlapBassPlayer(ElectricBassModel& m, int program) : BassLinePlayer(m), prog_(program) {
  wait_ = noteLeadsApplied() ? noteLead(m.instrument()) : 0.0;
  offDamp_ = knob("PJ_SLAP_OFFDAMP", 60);
  popBias_ = std::max(0.2, knob("PJ_SLAP_POP", 1.0));
  thumbV_ = knob("PJ_SLAP_THUMBV", 1.0);
  thumbAt_ = knob("PJ_SLAP_THUMBAT", 0.265);
  ghostV_ = knob("PJ_SLAP_GHOST", 40);
  lhSlap_ = knob("PJ_SLAP_LEFT", 1) > 0.5;  // (the fretting hand's slap; 0: a plain ghost, as until 2026-12-04)
  log_ = knob("PJ_SLAP_LOG", 0) > 0.5;
  force_ = int(knob("PJ_SLAP_FORCE", 0));
  flesh_ = knob("PJ_SLAP_FLESH", 0.0);
  thumbAngle_ = knob("PJ_SLAP_THUMBANGLE", 1.3);
  thumbLight_ = knob("PJ_SLAP_THUMBLIGHT", 0.5);
  for (int i = 0; i < 128; ++i) { tech_[i] = kThumb; rise_[i] = 0; delay_[i] = 0; offAt_[i] = -10; }
}

SlapBassPlayer::~SlapBassPlayer() {
  if (knob("PJ_SLAP_COUNT", 0) > 0.5)
    std::fprintf(stderr, "slap: thumbs %d pops %d ghosts %d hammers %d pulls %d upstrokes %d (left-hand slaps %d of the ghosts)\n", count_[0], count_[1],
                 count_[2], count_[3], count_[4], count_[5], count_[6]);
}

void SlapBassPlayer::noteOn(int midi, int velocity) {
  midi = std::clamp(midi, 0, 127);
  Pend p{midi, std::clamp(velocity, 1, 127), now_, true};
  p.plan = takeStroke();
  // (Legato: the key before it still down, or let go only just now.)
  for (const Pend& o : pend_)  // (the same key again in the same moment: one stroke)
    if (o.on && o.midi == midi && o.t == now_) return;
  p.prevHeld = lastArr_ >= 0 && (keyDown_[lastArr_] || now_ - offAt_[lastArr_] < 0.03);
  lastArr_ = midi;
  keyDown_[midi] = true;
  pend_.push_back(p);
  blowing_ = true;
}

void SlapBassPlayer::noteOff(int midi) {
  midi = std::clamp(midi, 0, 127);
  keyDown_[midi] = false;
  offAt_[midi] = now_;
  pend_.push_back({midi, 0, now_, false});
}

// What this note is (research/slap_bass_1.md 5.5; slap_bass_2.md 5.2), from the line so far and
// what of the coming one the player has already seen (its release, the next key).
void SlapBassPlayer::decide(size_t k) {
  Pend& p = pend_[k];
  p.decided = true;
  const double v = p.vel;
  double dur = -1, next = -1;
  int nextMidi = -1;
  bool chordTop = false, chordAny = false;
  int chordLow = p.midi;
  for (size_t j = 0; j < pend_.size(); ++j) {
    const Pend& o = pend_[j];
    if (j > k && !o.on && o.midi == p.midi && dur < 0) dur = o.t - p.t;
    if (j > k && o.on && next < 0 && o.t - p.t > 0.03) { next = o.t - p.t; nextMidi = o.midi; }
    if (j != k && o.on && std::fabs(o.t - p.t) <= 0.03) {
      chordAny = true;
      if (o.midi < p.midi) chordTop = true;
      chordLow = std::min(chordLow, o.midi);
    }
  }
  if (!chordAny && chord_ > 1) chord_ = 1;
  if (p.t - lowT_ > 2.0 || p.midi < lowMidi_) { lowMidi_ = p.midi; lowT_ = p.t; }
  const int d = lastMidi_ >= 0 ? p.midi - lastMidi_ : 99;
  const double gap = p.t - lastT_;
  // A ghost: soft, and short (if seen: its release or the next key within 90 ms).
  const bool shortNote = (dur >= 0 && dur < 0.09) || (dur < 0 && next >= 0 && next < 0.09);
  // (A key not seen let go within the time the player sees ahead is held: no ghost, however soft. PJ_SLAP_SOFTHELD 0: a
  // note under PJ_SLAP_GHOST a ghost at any length, as before.)
  static const bool kHeld = knob("PJ_SLAP_SOFTHELD", 1) > 0;
  const bool heldOn = kHeld && (dur >= 0.12 || (dur < 0 && wait_ >= 0.05 && !(next >= 0 && next < 0.12)));
  const bool ghost = heldOn ? false : prog_ == 2 ? v < ghostV_ && (dur < 0 || dur < 0.12) : v < ghostV_ || (v < ghostV_ + 15 && shortNote);
  // A pop wanted? GM 37: a leap up from the last thumbed note (9-16 semitones within 1 s), an
  // accented high note, the top of a double stop. GM 38: everything from D2 up, except a note a
  // pop a tenth or an octave up comes straight after (that one is the thumb's).
  bool pop = false;
  const int dt = thumbMidi_ >= 0 ? p.midi - thumbMidi_ : -99;
  // (A double stop all on the D and G strings: both popped, index and middle.)
  if (chordAny && chordLow >= 38) chordTop = true;
  if (prog_ == 1) {
    pop = (p.t - thumbT_ < 1.0 && dt >= 9 / popBias_ && dt <= 16) || (p.midi >= lowMidi_ + 12 && v >= meanVel_ + 8 / popBias_ && p.midi >= 45) ||
          chordTop || p.midi >= 64 - 8 * (popBias_ - 1);
  } else {
    pop = p.midi >= 38 || chordTop;
    if (pop && !chordTop && nextMidi >= 0 && next < 0.3 && nextMidi - p.midi >= 10 && nextMidi - p.midi <= 16 && p.midi < 50) pop = false;
  }
  // (PJ_SLAP_FORCE, for measuring: 1 every note thumbed, 2 every note popped.)
  if (force_ == 1) pop = false;
  if (force_ == 2) pop = true;
  // The fretting hand's own slap (research/slap_bass_1.md 2.4, 5.5 item 5): a ghost straight after a thumb (within 0.2 s)
  // in a line that pops (the next key seen to be a pop; or, half the time, a pop within the last 1.2 s), Mark King's
  // triplet: thumb, the left hand flat across the strings, pop. (A file's keys are seen 60 ms ahead: a sixteenth's next key mostly is not.)
  if (ghost && !force_ && lhSlap_ && lastT_ == thumbT_ && p.t - thumbT_ < 0.2) {
    const int dn = thumbMidi_ >= 0 ? nextMidi - thumbMidi_ : -99;
    const bool popNext = next >= 0 && next < 0.2 &&
                         (prog_ == 1 ? (dn >= 9 / popBias_ && dn <= 16) || nextMidi >= 64 - 8 * (popBias_ - 1) : nextMidi >= 38);
    if (popNext || (p.t - popT_ < 1.2 && leftRng_.unit() < 0.5)) {  // (a groove's ghost: the hand or the thumb muted, half and half)
      p.tech = kLeft;
      p.pre = 0.002;
      rise_[p.midi] = 0;
      return;
    }
  }
  if (ghost && !force_) {
    p.tech = kGhost;
    p.pre = pop && p.midi >= 38 ? 0.010 : 0.0015;
    rise_[p.midi] = pop && p.midi >= 38 ? 0.010 : 0;
    return;
  }
  if (!force_ && (p.plan.how == BassStroke::kSlur || p.plan.how == BassStroke::kSlide) && !chordAny) {
    p.tech = d > 0 ? kHammer : kPull;  // (the plan's; where the string is not there any more: struck)
    p.pre = 0;
  } else if (!force_ && p.prevHeld && !chordAny && gap < 0.2 && std::abs(d) >= 1 && std::abs(d) <= 3 && v <= lastVel_ + 10) {
    p.tech = d > 0 ? kHammer : kPull;
    p.pre = 0;
  } else if (pop) {
    p.tech = kPop;
    // The hook: 12-25 ms, slower on soft pops.
    p.pre = (0.025 - 0.012 * v / 127) * (0.9 + 0.2 * ur());
    rise_[p.midi] = p.pre;
  } else {
    p.tech = kThumb;
    p.pre = 0.0015;
  }
  lastMidi_ = p.midi;
  lastT_ = p.t;
  lastVel_ = p.vel;
  meanVel_ += 0.15 * (v - meanVel_);
  if (p.tech == kThumb) { thumbMidi_ = p.midi; thumbT_ = p.t; }
  if (p.tech == kPop) popT_ = p.t;
}

void SlapBassPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    // Each key decided 30 ms before the hook may begin, struck when its time comes (its hook
    // that much early), in the order they came; a release at its time.
    for (size_t k = 0; k < pend_.size(); ++k)
      if (pend_[k].on && !pend_[k].decided && now_ - pend_[k].t >= wait_ - 0.03) decide(k);
    while (!pend_.empty()) {
      const Pend& p = pend_.front();
      const double age = now_ - p.t;
      if (p.on) {
        // (Keys that came together are struck together, when the one that needs longest
        // begins; the others wait in their stroke: the thumb starts further off, the hook is slower.)
        size_t g = 1;
        double pre = p.pre;
        bool ready = p.decided;
        for (; g < pend_.size() && pend_[g].on && pend_[g].t - p.t <= 0.03; ++g) {
          pre = std::max(pre, pend_[g].pre);
          ready = ready && pend_[g].decided;
        }
        if (!ready || age < wait_ - pre) break;
        for (size_t j = 0; j < g; ++j) {
          tech_[pend_[j].midi] = pend_[j].tech;
          delay_[pend_[j].midi] = wait_ > 0 ? pre - pend_[j].pre : 0.0;
          strokeNext(pend_[j].plan);
          BassLinePlayer::noteOn(pend_[j].midi, pend_[j].vel);
        }
        pend_.erase(pend_.begin(), pend_.begin() + g);
        continue;
      } else {
        if (age < wait_) break;
        BassLinePlayer::noteOff(p.midi);
      }
      pend_.erase(pend_.begin());
    }
    BassLinePlayer::render(out + i, m);
    now_ += m / fs_;
    if (log_) {
      // (PJ_SLAP_LOG: the fret contacts, block by block: time, string, samples touching, frets.)
      for (int s = 0; s < n_; ++s) {
        uint32_t w = 0;
        const int h = m_.bass().fretHits(s, &w);
        if (h) say(stderr, "fret %.5f %d %d %x\n", now_, s, h, w);
      }
    }
  }
  if (!pend_.empty()) blowing_ = true;
}

void SlapBassPlayer::begin(int count) {
  chord_ = count;
  chordIdx_ = 0;
}

double SlapBassPlayer::cost(int s, int fret, const Asked& a) {
  const int t = tech_[std::clamp(a.midi, 0, 127)];
  // (A double stop: leave the strings above for the notes above.)
  if (s > n_ - chord_ + chordIdx_) return 20;
  if (t == kPop) {
    // (GM 38 keeps the hand up the neck to pop on the D and G strings; GM 37 a little.)
    if (pos(s) < 2) return prog_ == 2 ? 8.0 : 3.0;
    return prog_ == 2 ? 0.15 * std::max(0, fret - 9) : 0.0;
  }
  if ((t == kHammer || t == kPull) && s == last_ && held_[s]) return -10;
  return 0;
}

void SlapBassPlayer::strike(int s, int fret, const Asked& a) {
  Guitar& g = m_.bass();
  const int midi = std::clamp(a.midi, 0, 127);
  int t = tech_[midi];
  const double v = std::clamp(a.velocity, 1, 127) / 127.0;
  const double dynK = 0.7 + 0.6 * std::clamp(dyn_, 0.0, 1.0);
  const int idx = chordIdx_++;
  const double L = g.spec().scale;
  // (a place behind the plucking hand, counted from the stopped end, mirrored to the saddle's end, where
  // the even modes' shapes have the other sign and no frets lie: the slap and the hammer as they were measured, heard and approved. PJ_SLAP_TRUEPLACE=1: where the hand
  // is. There the slap, its speed as it stands, is 14 dB softer and no longer over in 10 ms: to be fitted again first)
  static const double kEnd = knob("PJ_SLAP_TRUEPLACE", 0) > 0 ? -1.0 : 1.0;
  auto struckAs = [&](int as) {  // (tech: what is played; asked: what was decided, where the string does not allow it)
    if (log_) say(stderr, "strike %.4f key %d v %d string %d fret %d tech %d asked %d\n", now_, midi, a.velocity, s, fret, as, int(tech_[midi]));
  };
  // Slurs: only on the string still ringing, the fret moved.
  if (t == kHammer || t == kPull) {
    if (s == last_ && held_[s] && fret != lastFret_ && (t == kHammer) == (fret > lastFret_)) {
      const int from = lastFret_;
      struckAs(t);
      g.fret(s, fret);
      g.mute(s, 0);
      const double len = L * std::exp2(-fret / 12.0);
      if (t == kHammer) {
        // The fingertip comes down on the string just behind its fret: a small knock (5 g at
        // ~1 m/s), 1 cm from where the string is stopped (kEnd).
        g.thump(s, (0.6 + 0.6 * v) * dynK, kEnd * 0.010, 1.45, 0.006, 0.005, 2e4, 40, 0.0003);
        ++count_[3];
      } else {
        // The finger leaving its fret pulls the string a little aside as it goes.
        const double x = len - L * std::exp2(-from / 12.0);
        g.pluckPad(s, (0.5e-3 + 1.0e-3 * v) * dynK, std::max(0.02, x), 0.3, 0.008, 0.002, 0.0006);
        ++count_[4];
      }
      return;
    }
    t = pos(s) >= 2 && (prog_ == 2 ? midi >= 38 : false) ? kPop : kThumb;
  }
  if (t == kPop && pos(s) < 2 && force_ != 2) t = kThumb;  // (PJ_SLAP_FORCE=2, for measuring: popped on any string)
  struckAs(t);
  g.mute(s, 0);
  if (t == kLeft) {
    // The fretting hand slapped flat across the strings near where it is (its four fingers, a finger a string, each a ~5 g
    // fingertip at 1.5-3 m/s, 12 mm of flesh): it drives them onto the frets under it and stays, muting them where it
    // lies: a "chk" with no pitch, over in ~10 ms (measured at the DI on E2: 10 dB under a thumb at v100, 9 dB over the
    // ghost thumb it replaces). PJ_SLAP_LHSPEED (x), PJ_SLAP_LHMASS (kg), PJ_SLAP_LHWIDTH (m), PJ_SLAP_LHMUTE (1/s).
    // (The thumb's contact, `at` from the nut: kEnd.)
    const double at = L - L * std::exp2(-std::max(hand_, 1.0) / 12.0) + 0.005;
    static const double kSp = knob("PJ_SLAP_LHSPEED", 1.5), kMass = knob("PJ_SLAP_LHMASS", 0.005), kWidth = knob("PJ_SLAP_LHWIDTH", 0.012),
                        kMute = knob("PJ_SLAP_LHMUTE", 200);
    const double sp = kSp * (0.9 + 1.1 * v) * dynK * (0.9 + 0.2 * leftRng_.unit());
    (void)ur();  // (the ghost's own draw, so that the strokes after it are the same with and without this hand)
    for (int k = 0; k < n_; ++k) {  // (a note still sounding is stopped by it too)
      g.fret(k, 0);
      g.mute(k, kMute, std::max(0.05, at));
      const double speed = sp * (0.9 + 0.2 * leftRng_.unit()), where = at + 0.004 * (leftRng_.unit() - 0.5), gap = 0.001 + 0.001 * leftRng_.unit();
      g.thump(k, speed, kEnd * where, 1.5, kWidth, kMass, 2e4, 30, gap, flesh_);
    }
    ++count_[2];
    ++count_[6];
    return;
  }
  if (t == kGhost) {
    // The fretting hand lies on the string without pressing it (where it would have fretted):
    // what sounds is the stroke and the frets, no pitch.
    const double at = L * std::exp2(-std::max(double(fret), hand_) / 12.0) - 0.01;
    g.fret(s, 0);
    g.mute(s, knob("PJ_SLAP_GHOSTMUTE", 200), std::max(0.05, at));
    ++count_[2];
    plucked(s, rise_[midi] > 0 && pos(s) >= 2 ? PluckTouch::kIndex : PluckTouch::kThumb, 1, PluckTouch::kDead);
    if (rise_[midi] > 0 && pos(s) >= 2) {
      g.pop(s, (0.8e-3 + 0.8e-3 * v) * dynK, 0.21 + 0.01 * ur(), -1.45, 0.006, rise_[midi] + delay_[midi], 0.0003);
    } else {
      const double sp = (0.8 + 0.8 * v) * dynK * thumbV_;
      g.thump(s, sp, thumbAt_ + 0.016 * (ur() - 0.5), 1.3, 0.015, 0.02, 3e4, 30, 0.002 + sp * delay_[midi], flesh_);
    }
    return;
  }
  g.fret(s, fret);
  if (t == kPop) {
    // The pop: the finger hooks under the string between the neck's end and the neck pickup,
    // pulls it out from the body and lets it slip off its callus; it slams back onto the frets.
    // (PJ_SLAP_RIG=1: firmer pop pull so pop peak stands with or over the thumb at equal velocity; 0: as before.)
    static const double kPopBoost = knob("PJ_SLAP_RIG", 1) > 0 ? knob("PJ_SLAP_POPBOOST", 1.22) : 1.0;
    // (PJ_SLAP_POP_EDGE=1, OrchestraReview Guitars #1: soft-limit extreme v > 0.88 pop depth to
    // keep v127 peaks clean under 0 dBFS while tightening finger slip for crisp metallic fret-slam; 0: prior.)
    static const bool kPopEdge = knob("PJ_SLAP_POP_EDGE", 1) > 0;
    const double vPop = kPopEdge && v > 0.88 ? 0.88 + 0.12 * std::tanh((v - 0.88) / 0.12) : v;
    const double depth = (prog_ == 2 ? 0.6e-3 + 6.5e-3 * fastPow(vPop, 1.6) : 0.5e-3 + 6.0e-3 * fastPow(vPop, 1.6)) * kPopBoost * dynK *
                         (0.9 + 0.2 * ur());
    const double from = std::clamp((prog_ == 2 ? 0.20 : 0.215) * std::exp2(0.35 * (1 - brightness_)) + 0.02 * (ur() - 0.5), 0.12, 0.3);
    const double angle = -1.45 + 0.16 * (ur() - 0.5);
    const double width = prog_ == 2 ? 0.003 : 0.006;
    const double slip = (prog_ == 2 ? 0.0003 - 0.0001 * v : 0.00035 - 0.0002 * v) * (kPopEdge ? 0.82 : 1.0);
    double rise = (rise_[midi] > 0 ? rise_[midi] : 0.02) + delay_[midi];
    if (idx > 0) rise += 0.003 + 0.005 * ur();  // (a double stop: the second finger a little after)
    plucked(s, idx > 0 ? PluckTouch::kMiddle : PluckTouch::kIndex, -1, PluckTouch::kPop);
    g.pop(s, depth, from, angle, width, rise, slip);
    ++count_[1];
    return;
  }
  // The thumb: down (the bony side of the joint, 15 mm), or up (the nail's side, 8 mm, weaker)
  // when thumbed notes come within 110 ms of each other.
  up_ = now_ - lastThumbAt_ < 0.11 ? !up_ : false;
  lastThumbAt_ = now_;
  // (The thinner strings struck as hard sound weaker, 10 dB from the E to the G: the player
  // digs in a little more on them, kLight^PJ_SLAP_THUMBLIGHT (0.5): their lightness to the 1/8.)
  // (The five-string's B, heavier than the E, as the E is than the A: 1 / 1.11 [E].)
  static const double kLight[5] = {0.90, 1.0, 1.11, 1.23, 1.47};
  const double speed = (0.4 + 2.9 * fastPow(v, 1.4)) * thumbV_ * dynK * (0.93 + 0.14 * ur()) * (up_ ? 0.65 : 1.0) *
                       fastPow(kLight[pos(s) + 1], thumbLight_);
  const double from = std::clamp(thumbAt_ * std::exp2(0.35 * (1 - brightness_)) + 0.016 * (ur() - 0.5), 0.15, 0.4);
  const double angle = up_ ? -thumbAngle_ + 0.16 * (ur() - 0.5) : thumbAngle_ + 0.16 * (ur() - 0.5);
  // A slow heavy note: a rest stroke (the thumb goes on and lies on the next string).
  const bool rest = !up_ && s < n_ - 1 && sinceNote_ > 0.35 && v > 0.6 && chord_ == 1;
  g.thump(s, speed, from, angle, up_ ? 0.008 : 0.015, 0.02, 3e4, rest ? 8 : 30, 0.002 + speed * delay_[midi], flesh_);
  if (rest && !held_[s + 1]) g.damp(s + 1, 80);
  plucked(s, PluckTouch::kThumb, up_ ? -1 : 1, PluckTouch::kSlap);
  ++count_[up_ ? 5 : 0];
}

}  // namespace pajupilli
