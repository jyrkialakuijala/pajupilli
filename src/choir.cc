#include <atomic>
// The choir (General MIDI 53 "Choir Aahs"): the parts, the singers and the dealing of the keys.
// See src/choir.h.
#include "choir.h"
#include "movers.h"
#include "heard.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <vector>

#include "band.h"
#include "ensemble.h"
#include "knob.h"
#include "vmath.h"
#include "maqam.h"
#include "singline.h"

namespace pajupilli {

const ChoirPart kChoirPart[kChoirParts] = {
    // name, range, at ease, divisi, tract (cm), female, breath, vibrato x
    {"bass", 31, 64, 40, 57, 3, 17.8, false, 0.15, 0.7},  // (G1 .. D2: the oktavists, initChoir)
    {"baritone", 45, 69, 45, 62, 3, 17.3, false, 0.17, 0.8},
    {"tenor", 48, 72, 50, 67, 3, 16.8, false, 0.20, 0.9},
    {"alto", 53, 77, 55, 72, 3, 15.5, true, 0.30, 1.0},
    {"mezzo-soprano", 57, 81, 59, 76, 3, 15.0, true, 0.32, 1.1},
    {"soprano", 60, 84, 64, 81, 3, 14.5, true, 0.35, 1.2},
};

namespace {

int& globalChoirStyle() {
  static int s = kChoirPlain;
  return s;
}

// PJ_CHOIR_STYLE over the piece's own (read once): -1 not set, "auto", or not understood.
int activeChoirStyle() {
  static const int kAsked = [] {
    const char* e = std::getenv("PJ_CHOIR_STYLE");
    if (!e || !*e || std::strcmp(e, "auto") == 0) return -1;
    auto is = [e](std::initializer_list<const char*> ws) {
      for (const char* w : ws) if (std::strcmp(e, w) == 0) return true;
      return false;
    };
    if (is({"off", "none", "plain", "no", "0"})) return int(kChoirPlain);
    if (is({"baroque", "lutheran"})) return int(kChoirBaroque);
    if (is({"gospel"})) return int(kChoirGospel);
    if (is({"bulgarian"})) return int(kChoirBulgarian);
    if (is({"georgian"})) return int(kChoirGeorgian);
    std::fprintf(stderr, "PJ_CHOIR_STYLE=%s not understood (off, auto, baroque, lutheran, gospel, bulgarian, georgian): the piece's own style used\n", e);
    return -1;
  }();
  return kAsked >= 0 ? kAsked : globalChoirStyle();
}

// The variants (see choir.h). The first is the default.
const ChoirVariant kChoirVariants[] = {
    // 53 Choir Aahs: every part on a dark choral [ɑ], a moderate attack (the section full in ~0.2 s).
    {"choir", {3, 3, 3, 3, 3, 3}, -1, 0.07, 0.12, 0, 1, 1, 1, 0x3f, 128, 0, 0, 0},
    // 54 Voice Oohs: the women lead (the men only below C4) on a rounded [u] (sopranos, mezzos) ..
    // [ʊ] (basses), the women's top opening toward [ɔ] (D5 .. G5); softer (lower pressures),
    // breathier, less vibrato, a soft "d" on firmer keys (one maker's "dooh"). The lungs rise with
    // tau ~147 ms at a phrase's first note (0.095 x 1.03 x the softness's 1.5; down to ~66 ms for quick notes
    // inside one, SingerPlayer::noteOn): a soft, coordinated onset builds its
    // pressure in 50-150 ms (research/choir.md 5.1). (First 0.055, tau ~75 ms, the section at half level in ~0.1 s,
    // within 2-3 dB of full in ~0.2 s; at 0.14, tau 0.19 s,
    // it was full only after ~0.5 s: an attack of 774 ms against the SoundFonts' 40-80,
    // research/gm_compare.md p053; rhythmic "ooh" parts dragged.)
    {"voice-oohs", {0.7, 0.6, 0.5, 0.3, 0.2, 0.2}, 2, 0.095, 0.2, 0.5, 1.3, 0.8, 1.1, 0x3f, 60, 0.4, 0, 0},
    // 92 Pad 4 (choir), sung by the same singers: a soft, warm [ɔ] .. [ɑ], coming in slowly
    // (the lungs' tau ~0.3 s) and dying away slowly, breathy, little vibrato, the entries widely
    // scattered: a bed of voices, distinct from Voice Oohs.
    {"choir-pad", {2.7, 2.6, 2.6, 2.5, 2.5, 2.5}, 2, 0.30, 0.6, 0.3, 1.1, 0.5, 1.8, 0x3f, 128, 0, 0.0, -2},
    // 86 Lead 6 (voice): a few singers of the choir as a lead voice, at most four in all (those
    // most at ease on the line): a clear [ɑ], a firm start with a soft "d", full vibrato, little
    // scatter (they sing as one), a little forward of the choir.
    {"voice-lead", {3, 3, 3, 3, 3, 3}, -1, 0.035, 0.10, 0, 0.8, 1.3, 0.4, 0x3f, 128, 0.3, 0, 3, 4},
};

const NoteInfo kChoirNotes[128] = {
#define N {"", 1}
#define N8 N, N, N, N, N, N, N, N
    N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8, N8
#undef N8
#undef N
};
const Design kChoirDesign = {nullptr, 0, nullptr, 0, kChoirNotes, 0, 0, false, nullptr, 0, {}, {}};

// The parts' singers as instruments (one per part: the seats' Voices).
const Instrument kChoirSeat[kChoirParts] = {
    {"choir-bass", 0, 31, 64, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kChoirDesign, "choir-singer"},
    {"choir-baritone", 0, 45, 69, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kChoirDesign, "choir-singer"},
    {"choir-tenor", 0, 48, 72, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kChoirDesign, "choir-singer"},
    {"choir-alto", 0, 53, 77, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kChoirDesign, "choir-singer"},
    {"choir-mezzo", 0, 57, 81, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kChoirDesign, "choir-singer"},
    {"choir-soprano", 0, 60, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kChoirDesign, "choir-singer"},
};

// The keys evened (dB, by the note sung, E2 .. C6 every 4 semitones): a lone key's choir measured
// (K-weighted, -note) rose 35 dB from E2 to C6 (the lungs' 1.4 x an octave, the radiation's
// 6 dB an octave, the sopranos' tuned R1, fewer singers low); a sampled GM choir is level within
// a few dB. Each singer's level is trimmed by its note to leave a gentle rise (0.15 dB a
// semitone). PJ_CHOIR_EVEN: the share of it (0: the physics' own levels).
double keyTrimDb(double note) {
  static const double kTrim[12] = {15.9, 10.3, 7.1, 3.9, 1.7, -1.1, -1.6, -0.8, -2.3, -2.2, -7.8, -12.0};
  static const double kEven = knob("PJ_CHOIR_EVEN", 1.0);
  const double x = std::clamp((note - 40) / 4, 0.0, 11.0);
  const int i = std::min(10, int(x));
  return kEven * (kTrim[i] + (x - i) * (kTrim[i + 1] - kTrim[i]));
}

double smooth(double x, double x0, double x1) {
  const double t = std::clamp((x - x0) / (x1 - x0), 0.0, 1.0);
  return t * t * (3 - 2 * t);
}

}  // namespace

// The choirs as instruments: G1 .. C7 (sounding; above C6 folded by octaves into the choir's range, kChoirPart's).
extern const Instrument kChoirInstruments[] = {
    {"choir", 0, 31, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kChoirDesign, "choir"},
    {"voice-oohs", 0, 31, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kChoirDesign, "choir"},
    {"choir-pad", 0, 31, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kChoirDesign, "choir"},
    {"voice-lead", 0, 31, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kString, &kChoirDesign, "choir"},
};
extern const int kNumChoirInstruments = int(sizeof kChoirInstruments / sizeof kChoirInstruments[0]);

const ChoirVariant& choirVariant(const Instrument& inst) {
  for (const ChoirVariant& v : kChoirVariants)
    if (std::strcmp(v.name, inst.name) == 0) return v;
  return kChoirVariants[0];
}
bool choirInstrument(const Instrument& inst) { return std::strcmp(inst.family, "choir") == 0; }
bool choirSinger(const Instrument& inst) { return std::strcmp(inst.family, "choir-singer") == 0; }

// ---- One singer ----

SingerModel::SingerModel(const Instrument& inst) : Tube(inst) {
  for (int p = 0; p < kChoirParts; ++p)
    if (&inst == &kChoirSeat[p]) part_ = p;
  g_.init(fs_, streamSeed(Stream::kChoirSingerUnset), 0);
  hum_.init(fs_);
}

void SingerModel::wake() {
  if (!asleep_) return;
  g_.reset();
  hum_.reset();
  asleep_ = false;
  quiet_ = 0;
}

void SingerModel::resetAir() {
  Tube::resetAir();
  g_.reset();
  hum_.reset();
  asleep_ = true;
  quiet_ = 0;
  last_ = 0;
}

void SingerModel::controlStep() {
  if (asleep_) return;
  const double dt = 16 / fs_;
  g_.setEffort(c_.effort);
  g_.control(c_.f0, c_.vowel, c_.lung, c_.breath, c_.vibDepth, c_.vibRate, 60, dt);
  if (c_.hum > 0 || hum_.amount() > 0) hum_.control(c_.hum, dt);
}

float SingerModel::sample() {
  if (asleep_) return 0;
  static const double kGain = knob("PJ_CHOIR_SINGER", 0.2);
  static const int kOnly = int(knob("PJ_CHOIR_ONLY", -1));
  double y = g_.sample();
  if (c_.hum > 0 || hum_.amount() > 0) y = hum_.process(float(y));
  // (asleep once its lungs are empty and its sound has died away for 0.1 s)
  if (c_.lung <= 0 && std::fabs(y) * c_.gain * kGain < 1e-6) {
    if (++quiet_ > 4800) asleep_ = true;
  } else {
    quiet_ = 0;
  }
  last_ = float(y);
  if (kOnly >= 0 && seat != kOnly) y = 0;
  return finish(float(kGain * c_.gain * y));
}

SingerPlayer::SingerPlayer(SingerModel& m)
    : Performer(m), m_(m), var_(&kChoirVariants[0]), part_(kChoirPart[m.part()]) {
  // (until seed() or a seat: its own, never a seeded voice's)
  voice(0, streamSeed(Stream::kChoirUnseededVoice, unsigned(m_.part())), streamSeed(Stream::kChoirSingerUnset));
}

// One of a pool of voices (a choir's singers are seated after: vary): its own singer, not voice 0's.
void SingerPlayer::seed(unsigned s) {
  if (!seated_) voice(0, streamSeed(Stream::kChoirPoolVoice, unsigned(m_.part()), s), streamSeed(Stream::kChoirPoolSinger, s));
  rng_.reseed(streamSeed(Stream::kChoirPlayer, s));
}

void SingerPlayer::vary(unsigned seat) {
  seated_ = true;
  voice(seat, streamSeed(Stream::kChoirSeat, unsigned(m_.part()), seat), streamSeed(Stream::kChoirSinger, seat));
}

// This singer's own (research/choir.md 11.2), fixed for its seat.
void SingerPlayer::voice(unsigned seat, uint64_t own, uint64_t noise) {
  rng_.reseed(own);
  wanderRng_.reseed(streamSeed(Stream::kChoirWander, unsigned(m_.part()), seat));
  auto trunc = [&](double sd, double lim) { return std::clamp(sd * gauss(), -lim, lim); };
  Singer::Voicing v;
  v.lengthCm = part_.lengthCm * (1 + trunc(0.04, 0.08));
  v.female = part_.female;
  // (its own vowel: R1 +-8 %, R2 +-6 % (sd) on the Singer's line)
  v.hump = trunc(0.015, 0.04);
  v.humpArea = std::exp(trunc(0.10, 0.25));
  v.lip = std::exp(trunc(0.10, 0.25));
  v.mouth = std::exp(trunc(0.08, 0.2));
  v.pharynx = std::exp(trunc(0.08, 0.2));
  v.cents = trunc(6, 15);
  v.jitter = 1;
  v.shimmer = 0.5;
  m_.seat = int(seat);
  m_.singer().init(fs_, noise, int(seat));  // (its own noise)
  m_.singer().setVoicing(v);
  vibRate_ = 5.3 + trunc(0.35, 0.9);
  vibExt_ = std::clamp(35 + 12 * gauss(), 10.0, 70.0) * part_.vibScale;
  vibDelay_ = std::clamp(0.3 + 0.1 * gauss(), 0.1, 0.6);
  levelDb_ = trunc(2.5, 6);
  strong_ = rnd() < 1.0 / 6;
  breath_ = std::clamp(part_.breath + 0.1 * (2 * rnd() - 1), 0.05, 0.6);
  vowelSeat_ = trunc(0.08, 0.2);  // (its own colour of the vowel, on top of its tract's)
}

bool SingerPlayer::setKnob(int k, double x) {
  if (k == 1) { knobVowel_ = 5 * std::clamp(x, 0.0, 1.0); return true; }
  if (k == 2) { knobOpen_ = std::clamp(x, 0.0, 1.0); return true; }
  return false;
}

void SingerPlayer::noteOn(int midi, int velocity) {
  onsetMissed("struck again");
  const bool slur = cur_ >= 0 && !releasing_ && lung_ > 1;
  // A fast run's slurred notes are each pulsed by the breath, not glided through like a siren: the pressure dips
  // and comes back over 40 % of the notes' spacing (25-60 ms), 25 % deep for notes under 0.25 s apart, none from
  // 0.4 s (a slow slur stays a glide); the pitch moves there a little faster (22 ms), a breath of air with each
  // (handover.md 43; coloratura's pulsed melisma). PJ_CHOIR_RUNPULSE: the depth (0: as before 2026-12-03).
  const double ioi = lastOnAt_ >= 0 ? clock_ - lastOnAt_ : 1e9;
  {
    static const double kPulse = knob("PJ_CHOIR_RUNPULSE", 0.25);
    const double fast = std::clamp((0.4 - ioi) / 0.15, 0.0, 1.0);
    glideTau_ = 0.035;
    if (slur && kPulse > 0 && fast > 0) {
      pulseAt_ = clock_;
      pulseLen_ = std::clamp(0.4 * ioi, 0.025, 0.06);
      pulseDepth_ = kPulse * fast;
      glideTau_ = 0.035 - 0.013 * fast;
      onsetAir_ += 0.08 * fast;
    }
    lastOnAt_ = clock_;
  }
  cur_ = midi;
  vel_ = velocity;
  keyDown_ = true;
  course_ = nextBody_ > 0 ? nextCourse_ : BodyCourse{}, nextCourse_ = BodyCourse{};
  body_ = nextBody_ > 0 ? nextBody_ : velocity, nextBody_ = 0;
  bodyAt_ = clock_;
  releasing_ = false;
  noteCents_ = std::clamp(4 * gauss(), -10.0, 10.0);
  jawJit_ = 0.04 * gauss();
  blowing_ = true;
  if (slur) return;  // (the pitch glides there: render)
  // (the last note still dying away in the same throat: the voice moves on from it, quickly, and does not jump in its
  // sounding tail. PJ_CHOIR_TAILGLIDE 0: a jump, as before)
  static const bool kTail = knob("PJ_CHOIR_TAILGLIDE", 1) > 0;
  const bool tail = kTail && lung_ > 100 && !m_.asleep();
  m_.wake();
  if (tail) glideTau_ = 0.015;
  else noteNow_ = midi;
  tuneFresh_ = !tail;  // (a fresh note begins at its own place in the chord, not at the last one's)
  regrowFrom_ = 0;
  reenter_ = false;
  startOff_ = std::clamp(-15 + 15 * gauss(), -50.0, 10.0);
  t_ = 0;
  breathing_ = false;
  nextBreath_ = 8 + 7 * rnd();
  onsetAir_ = 0.25 + 0.3 * var_->softness;
  onsetLogAt_ = clock_, onsetT50_ = -1;
  // How quickly the note speaks (the lungs' rise, x the variant's attack): the singer's articulation, not the key's
  // velocity (the owner, 2026-12-06: "the velocities should not relate to the initial ramp up speed of the choir's
  // note"; before, x 1.6 - 0.9 v / 127: 1.29 at velocity 40, 0.70 at 127, the onset's 90 % in 237 against 120 ms at
  // F2). x 1 at a phrase's first note (a rest of 0.6 s or more before it: the breath taken, the tone begun
  // calmly; the old factor's at velocity 80, about General MIDI's mf); a note sung anew inside a phrase, the air
  // ready and only the glottis to restart, down to x 0.75 by a gap of 0.15 s; notes coming quickly speak quickly,
  // x the spacing / 0.5 s down to x 0.6; a low voice's heavier folds a little slower, x 2^((54 - key) / 72), 0.9 ..
  // 1.1 (F2 x 1.1, A4 x 0.9). (A slur's glide is the pitch's: render.) PJ_CHOIR_VELONSET 1: as before.
  static const bool kVelOnset = knob("PJ_CHOIR_VELONSET", 0) > 0;
  if (kVelOnset) {
    onsetMul_ = 1.6 - 0.9 * velocity / 127.0;
  } else {
    const double art = 0.75 + 0.25 * smooth(clock_ - offAt_, 0.15, 0.6);
    const double tempo = std::clamp(ioi / 0.5, 0.6, 1.0);
    const double reg = std::clamp(std::exp2((54 - midi) / 72.0), 0.9, 1.1);
    onsetMul_ = (1.6 - 0.9 * 80 / 127.0) * art * tempo * reg;
  }
  // (a bell group's first note in a busy texture, src/busylight.h: a clear start, then the body falling away: the
  // onset as the director planned it, BodyCourse::onset)
  if (course_.speaks) onsetMul_ *= std::clamp(double(course_.onset), 0.3, 1.5);
  // (a soft "d": the tongue on the ridge, released ~20-30 ms in)
  if (var_->consonant > 0 && var_->consonant * (0.4 + 0.6 * velocity / 127.0) > 0.25) {
    m_.singer().setConstriction(0.85, 0.01);
    dClock_ = 0;
  }
}

// (PJ_CHOIR_ONSETLOG: an onset over before its lungs were at 90 %)
void SingerPlayer::onsetMissed(const char* why) {
  static const bool kOnsetLog = std::getenv("PJ_CHOIR_ONSETLOG") != nullptr;
  if (kOnsetLog && onsetLogAt_ >= 0)
    std::fprintf(stderr, "choir onset: seat %d key %d: 90 %% not reached, %s after %.0f ms at %.0f Pa\n", m_.seat, cur_, why, 1000 * (clock_ - onsetLogAt_), lung_);
  onsetLogAt_ = -1;
}

void SingerPlayer::noteOff(int midi) {
  if (midi != cur_) return;
  onsetMissed("let go");
  keyDown_ = false;
  if (!hold_) releasing_ = true, offAt_ = clock_;
}

void SingerPlayer::setHold(bool h) {
  hold_ = h;
  // Releasing sustain releases any note whose key went up while held (PJ_CHOIR_HOLD_REL=1; 0: prior).
  static const bool kHoldRel = knob("PJ_CHOIR_HOLD_REL", 1) > 0;
  if (kHoldRel && !h && cur_ >= 0 && !keyDown_ && !releasing_) {
    releasing_ = true;
    offAt_ = clock_;
  }
}

void SingerPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  const ChoirVariant& V = *var_;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    const double dt = m / fs_;
    tick(dt);
    t_ += dt;
    clock_ += dt;
    const int cStyle = activeChoirStyle();
    // The tract's narrowing, set here alone: the "d" while the tongue is up (noteOn), else a style's ring (Gospel,
    // Bulgarian: the chest's and twang's 2-4 kHz), else none. (Until 2026-12-20 the ring took the place of the "d".)
    if (dClock_ < 1e8 && (dClock_ += dt) > 0.022) {
      m_.singer().setConstriction(0.85, 0);
      dClock_ = 1e9;
    }
    if (const bool ring = cStyle == kChoirGospel || cStyle == kChoirBulgarian; dClock_ > 1e8 && (ring || ringOn_)) {
      if (ring) m_.singer().setConstriction(0.12, 0.22);
      else m_.singer().setConstriction(0.85, 0);
      ringOn_ = ring;
    }
    // Staggered breathing in a long note: out for half a second or so, every 8-15 s.
    if (cur_ >= 0 && !releasing_) {
      // (not over a new note's start: the breath waits until it has spoken)
      if (!breathing_ && t_ > nextBreath_ && clock_ - lastOnAt_ > 0.35) {
        breathing_ = true;
        breathEnd_ = t_ + 0.45 + 0.4 * rnd();
      } else if (breathing_ && t_ > breathEnd_) {
        breathing_ = false;
        nextBreath_ = t_ + 8 + 7 * rnd();
        reenter_ = true;  // (back in softly, the vibrato grown anew. PJ_CHOIR_REENTER 0: as a note's start, as before)
        static const bool kReenter = knob("PJ_CHOIR_REENTER", 1) > 0;
        if (kReenter) regrowFrom_ = t_;
        else reenter_ = false;
      }
    }
    // The lungs: velocity, dynamics and expression on a log scale (research/choir.md 5.3), up
    // 1.4 x an octave above the part's middle.
    const double note = cur_ >= 0 ? cur_ : noteNow_;
    static const double kVelExp = knob("PJ_CHOIR_VELEXP", 1.7);
    // (a held part's accent the onset's: the key's velocity through the onset, then the body's, PJ_VELBODY_HOLD
    // past the onset's own time, PJ_VELBODY_TAU)
    static const double kBodyHold = knob("PJ_VELBODY_HOLD", 0.04), kBodyTau = knob("PJ_VELBODY_TAU", 0.1);
    // (the lungs' own rise, slower than the variant's nominal one: the accent lasts until it is heard. PJ_CHOIR_ACCRISE 0:
    // the nominal, as before)
    static const bool kAccRise = knob("PJ_CHOIR_ACCRISE", 1) > 0;
    const double bodyAge = clock_ - bodyAt_ - kBodyHold - V.attack * (kAccRise ? std::max(1.0, onsetMul_ * (1 + V.softness)) : 1.0);
    // (a body planned over the note, bodyCourseNext: from the key, led by the lungs' lag)
    static const double kBellLead = knob("PJ_BELL_LEAD_CHOIR", 0.08);  // (led by the lungs' own fall, V.release)
    const double bodyC = course_.on() ? std::clamp(body_ + course_.at(clock_ - bodyAt_ + kBellLead), 1.0, 127.0) : double(body_);
    const double velNow = bodyC + (vel_ - bodyC) * (bodyAge < 0 ? 1.0 : std::exp(-bodyAge / kBodyTau));
    const double L = std::clamp(fastPow(velNow / 127.0, kVelExp) + 0.6 * (dyn_ - 0.5) + breathCtl_, 0.03, 1.15);
    const double mid = 0.5 * (std::max(part_.lo, 40) + part_.hi);  // (the bass as from E2: the oktavists' depths aside)
    double press = 400 * fastPow(3500.0 / 400, L) * (1 - 0.3 * V.softness);
    const double pitchMul = std::clamp(fastPow(1.4, (note - mid) / 12), 0.6, 2.0);
    press = std::min(press * pitchMul, 5000.0);
    static const bool kBulgRing = knob("PJ_CHOIR_BULG_RING", 1) > 0;
    if (cStyle == kChoirBulgarian && kBulgRing) press = std::min(press * 1.45, 5000.0);  // Bulgarian open-throat chest ring
    else if (cStyle == kChoirGospel || cStyle == kChoirBulgarian) press = std::min(press * 1.35, 5000.0);  // Gospel / Bulgarian: chest, firmer
    // (a bell group's first note: the diaphragm's and the body's impulse as it speaks, the appoggio's accent, before the
    // fall; BodyCourse::impulse of the pressure, a raised-cosine hump PJ_BELL_IMPULSE_AT .. + PJ_BELL_IMPULSE_LEN s
    // from the key: src/busylight.h)
    if (course_.impulse > 0) {
      static const double kAt = knob("PJ_BELL_IMPULSE_AT", 0.02), kLen = knob("PJ_BELL_IMPULSE_LEN", 0.12);
      const double x = (clock_ - bodyAt_ - kAt) / std::max(0.01, kLen);
      if (x > 0 && x < 1) press *= 1 + course_.impulse * 0.5 * (1 - std::cos(2 * M_PI * x));
    }
    const bool on = cur_ >= 0 && !releasing_ && !breathing_;
    // (back from a breath in a long note or a slurred line: the model, asleep once its lungs were empty for 0.1 s,
    // woken; before 2026-12-06 it stayed asleep, and a line slurred on past each singer's first breath, 8-15 s in,
    // lost its singers one by one)
    if (on && m_.asleep()) m_.wake();
    const double target = on ? press : 0;
    double tau;
    static const bool kChoirGlottis = knob("PJ_CHOIR_GLOTTIS", 1) > 0;
    const double styleTau = cStyle == kChoirGospel ? 0.35
                            : (cStyle == kChoirBulgarian && kBulgRing) ? 0.45
                            : (cStyle == kChoirBaroque && kChoirGlottis) ? 0.65
                                                             : 1.0;
    if (target > lung_) tau = V.attack * onsetMul_ * (1 + V.softness) * styleTau * (reenter_ ? 1.6 : 1.0);
    else tau = breathing_ ? 0.05 : V.release;
    lung_ += (1 - std::exp(-dt / tau)) * (target - lung_);
    // (PJ_CHOIR_ONSETLOG: each fresh onset's lungs, how long from the key to 50 % and 90 % of the pressure aimed at)
    if (static const bool kOnsetLog = std::getenv("PJ_CHOIR_ONSETLOG") != nullptr; kOnsetLog && onsetLogAt_ >= 0 && on && target > 0) {
      if (onsetT50_ < 0 && lung_ >= 0.5 * target) onsetT50_ = clock_ - onsetLogAt_;
      if (lung_ >= 0.9 * target) {
        std::fprintf(stderr, "choir onset: seat %d key %d vel %d dyn %.2f: tau %.0f ms, 50 %% at %.0f ms, 90 %% at %.0f ms, %.0f Pa\n", m_.seat, cur_,
                     vel_, dyn_, 1000 * tau, 1000 * onsetT50_, 1000 * (clock_ - onsetLogAt_), target);
        onsetLogAt_ = -1;
      }
    }
    if (!on && lung_ < 2) {
      lung_ = target > 0 ? lung_ : 0;
      if (releasing_ && lung_ == 0) { cur_ = -1; releasing_ = false; }
    }
    blowing_ = cur_ >= 0 || lung_ > 0;
    // The knobs, glided (~40 ms: no click as they turn).
    const double kg = 1 - std::exp(-dt / 0.04);
    double vowelTo = knobVowel_ >= 0 ? knobVowel_ : V.vowel[m_.part()];
    // (a style colours the variant's own vowel: not one set by the knob K2, nor a rounded one (the oohs), which stays
    // what it is; K3 opens and closes about the style's openness. Until 2026-12-20 a gospel's or a Bulgarian piece's
    // oohs were sung on an open [a] and K3 did nothing there.)
    const bool rounded = V.vowel[m_.part()] < 1.5;
    if (knobVowel_ >= 0 || (rounded && cStyle != kChoirBaroque)) {}
    else if (cStyle == kChoirBaroque) vowelTo = std::min(5.0, vowelTo + 0.35);  // Baroque/Lutheran: brighter [a]
    else if (cStyle == kChoirBulgarian && kBulgRing) vowelTo = std::max(vowelTo, 4.0);  // Bulgarian: bright open-throat [a]
    else if (cStyle == kChoirGospel || cStyle == kChoirBulgarian) vowelTo = std::max(vowelTo, 3.7);  // Gospel/Bulgarian: open [a]
    vowelNow_ = vowelNow_ < 0 ? vowelTo : vowelNow_ + kg * (vowelTo - vowelNow_);
    const double openTarget = knobOpen_ + (rounded ? 0.0
                                           : cStyle == kChoirBulgarian && kBulgRing ? 1.15
                                           : cStyle == kChoirGospel || cStyle == kChoirBulgarian ? 0.95
                                                                                                : 0.0);
    openNow_ += kg * (openTarget - openNow_);
    const double openJaw = openNow_ > 0.5 ? 1.2 * (openNow_ - 0.5) : -0.6 * (0.5 - openNow_);
    const double openAir = (cStyle == kChoirGospel || cStyle == kChoirBulgarian) ? 0.0 : openNow_ < 0.5 ? 0.6 * (0.5 - openNow_) : -0.2 * (openNow_ - 0.5);
    // The breath: the part's and the seat's chink, more at the onset (it fades in ~60 ms) and as
    // the voice lets go.
    onsetAir_ *= std::exp(-dt / 0.06);
    const double breath = std::clamp((breath_ * V.breath * (cStyle == kChoirGospel || cStyle == kChoirBulgarian ? 0.2 : 1.0)) + openAir + onsetAir_ + (releasing_ || breathing_ ? 0.25 : 0) +
                                         0.3 * (air_ - 0.35), 0.0, 1.0);
    // The pitch: a slur glides (~80 ms), a fresh start comes in a little flat (60 ms).
    if (cur_ >= 0) noteNow_ += (1 - std::exp(-dt / glideTau_)) * (cur_ - noteNow_);
    startOff_ *= std::exp(-dt / 0.06);
    // The chord's tuning (Ensemble::choirTune): heard and followed in ~80 ms.
    if (tuneFresh_) tuneNow_ = ear_ ? earCents_ : 0, tuneFresh_ = false;
    tuneNow_ += (1 - std::exp(-dt / 0.08)) * ((ear_ ? earCents_ : 0) - tuneNow_);
    const double cents = noteCents_ + startOff_ + tuneNow_ + 200 * roll_;
    const double f0 = tunedHz(noteNow_) * std::exp2(cents / 1200);
    // The vibrato: after its delay, in over ~0.35 s.
    // (-play: the director's vibrato on the seat's own: its depth (none on a short note, more at a
    // climax, less in an accompaniment) and rate as factors, its delay with the seat's own
    // difference from the usual 0.3 s, so the singers still come in one by one; PJ_CHOIR_DIRVIB 0:
    // the seat's alone, as before)
    static const bool kDirVib = knob("PJ_CHOIR_DIRVIB", 1) > 0;
    const bool dir = kDirVib && cued_;
    const double vDelay = dir ? std::max(0.05, double(cue_.v[kCueVibDelay]) + vibDelay_ - 0.3) : vibDelay_;
    // (grown as the lead singer's (SingerDesign.md step 8, "the choir's seats on the same rows"; the owner of the lead's,
    // 2026-12-07: "beautiful, exactly what I wanted"): from 0.5 cents by doublings, then bending into the extent
    // (vibGrown, src/singline.h), on an urge that rises from -1 to 1 as a critically damped row from 0.75 of the
    // delay with PJ_CHOIR_VIB_TAU, 0.3 s: the full extent about 1.2 s after, where it was 0.35 s, a ramp from
    // nothing. And narrower when soft (the owner, 2026-12-08, of the lead: "in piano or pianissimo, I'd expect less
    // vibrato, perhaps 60 % of the amplitude of vibrato in forte"): PJ_CHOIR_VIB_SOFT, 0.6, of the extent at the
    // lungs' level of velocity 61.5 (the lead's -6 dB against mezzo forte) and under, whole from 89.6 (+3 dB) up,
    // an S-curve between, the expression's and the director's dynamics in it. PJ_CHOIR_VIB_GROW=0: the ramp, the
    // same at every level, as before.)
    static const bool kGrow = knob("PJ_CHOIR_VIB_GROW", 1) > 0;
    static const double kGrowTau = knob("PJ_CHOIR_VIB_TAU", 0.3), kSoftVib = knob("PJ_CHOIR_VIB_SOFT", 0.6);
    double vib;
    {
      double extent = vibExt_ * V.vibrato * (dir ? double(cue_.v[kCueVibDepth]) : 1.0);
      if (cStyle == kChoirBaroque) extent = std::min(extent * 0.25, 7.5);  // Baroque/Lutheran: <= 13 c
      else if (cStyle == kChoirBulgarian) extent *= 0.25;  // Bulgarian: straighter chest sound
      // MIDI CC 1 / mod wheel adds expressive choral vibrato (PJ_CHOIR_MODVIB=1; 0: ignored).
      static const bool kModVib = knob("PJ_CHOIR_MODVIB", 1) > 0;
      const double wheel = kModVib ? std::max(modWheel_, flutter_) : 0.0;
      if (wheel > 0.05) extent += 35.0 * wheel;
      if (!kGrow) {
        vib = extent / 100 * smooth(t_ - regrowFrom_, vDelay, vDelay + 0.35);
      } else {
        const double x = std::max(0.0, (t_ - regrowFrom_ - 0.75 * vDelay) / std::max(0.02, kGrowTau));
        const double urge = -1 + 2 * (1 - (1 + x) * std::exp(-x));
        static const double kLSoft = fastPow(61.5 / 127, kVelExp), kLLoud = fastPow(89.6 / 127, kVelExp);
        const double u = std::clamp((L - kLSoft) / (kLLoud - kLSoft), 0.0, 1.0);
        const double soft = kSoftVib + (1 - kSoftVib) * u * u * (3 - 2 * u);
        vib = extent > 0 ? soft * vibGrown(float(extent), float(urge)) / 100 : 0.0;
      }
    }
    // (a cue comes to every singer, those on a held note too: the vibrato moves to it over ~0.1 s, not in one step.
    // PJ_CHOIR_VIBGLIDE 0: at once, as before)
    static const double kVibGlide = knob("PJ_CHOIR_VIBGLIDE", 0.1);
    if (kVibGlide > 0 && t_ > 0.05) vibNow_ += (1 - std::exp(-dt / kVibGlide)) * (vib - vibNow_);
    else vibNow_ = vib;
    // (and a held note's own slow unevenness: the vibrato's rate 3 % and extent 12 %, the lungs 2.5 %, the breath 6 %
    // (rms), each wandering over ~0.4 and ~2 s. PJ_CHOIR_WANDER x; 0: none, as before)
    static const double kWander = knob("PJ_CHOIR_WANDER", 1);
    double wan[4] = {0, 0, 0, 0};
    if (kWander > 0)
      for (int w = 0; w < 4; ++w) {
        static constexpr double kTau[2] = {0.4, 2.0};
        for (int q = 0; q < 2; ++q) {
          const double keep = std::exp(-dt / kTau[q]);
          wander_[w][q] = keep * wander_[w][q] + std::sqrt(1.5 * (1 - keep * keep)) * wanderRng_.sym();
        }
        wan[w] = kWander * std::clamp(wander_[w][0] + wander_[w][1], -2.5, 2.5);
      }
    vib = vibNow_ * (1 + 0.12 * wan[1]);
    // The vowel: the part's; the women's top opening toward the variant's high vowel.
    double vowel = std::clamp(vowelNow_ + vowelSeat_, 0.0, 5.0);
    if (part_.female && V.highVowel >= 0) vowel += (V.highVowel - vowel) * smooth(noteNow_, 74, 79);
    // (and above G5 on toward [ɑ]: no rounded vowel's R1 reaches past ~770 Hz however wide the jaw ([ɔ] at its best
    // 767, [u] 650), so the oohs' and the pad's sopranos fell 9-13 dB from G5 to C6 with R1 under f0; a soprano
    // there opens the vowel (vowel modification: above ~E5 the vowels converge, Sundberg), the colour going with
    // the note. PJ_CHOIR_TOPOPEN: the share (0: as before 2026-12-05).)
    static const double kTopOpen = knob("PJ_CHOIR_TOPOPEN", 1);
    if (part_.female && vowel < 3) vowel += (3 - vowel) * kTopOpen * smooth(noteNow_, 79, 84);
    // Resonance tuning: the women keep R1 just above f0 once f0 nears it; the men nudge R1 onto
    // 2 f0 when it is near. Track concert pitch / maqam via tunedHz (PJ_CHOIR_R1PITCH=1; 0: fixed 440).
    static const bool kR1Pitch = knob("PJ_CHOIR_R1PITCH", 1) > 0;
    const double f0n = kR1Pitch ? tunedHz(noteNow_) : 440 * std::exp2((noteNow_ - 69) / 12);
    // (R1 found at the singer's steady breath, the seat's and the knobs': not the onset's extra air, nor
    // whatever the chink was when the table was first asked (0.2 at a fresh seat, where the sopranos sing
    // 0.25 .. 0.6: R1 aimed 70 Hz low, the jaw opened too far). PJ_CHOIR_R1BREATH 0: as before 2026-12-05.)
    static const bool kR1Breath = knob("PJ_CHOIR_R1BREATH", 1) > 0;
    if (kR1Breath) m_.singer().setTuneBreath(std::clamp(breath_ * V.breath + openAir + 0.3 * (air_ - 0.35), 0.0, 1.0));
    double jaw = 0;
    if (part_.female) {
      // (where R1 is aimed: f0 + 20 Hz before 2026-12-05. Measured on one soprano (15 cm, the line alone, the jaw
      // swept), the level is highest with R1 ~10 % above f0 up to E5 ([u] at C5: R1 at 1.16 f0 9.8 dB, at f0 + 20 6.0),
      // ~5 % at A5 ([ɑ]: 1.05 f0), and at f0 or a little under by C6, where opening the jaw further costs more than
      // R1 brings (R1 at f0 + 20: 14.1 dB, at 0.92 f0: 17.0); Henrich, Smith & Wolfe 2011: R1 "slightly above f0".
      // PJ_CHOIR_R1ABOVE: the share above f0 under ~750 Hz, none by 1050.)
      static const double kAbove = knob("PJ_CHOIR_R1ABOVE", 0.1);
      const double aim = kR1Breath ? f0n * (1 + kAbove * std::clamp((1050 - f0n) / 300, 0.0, 1.0)) : f0n + 20;
      jaw = std::max(0.0, m_.singer().jawFor(vowel, aim));
    } else {
      const double j2 = m_.singer().jawFor(vowel, 2 * f0n + 10);
      // (the whole way within 0.12, less beyond, none from 0.25: the correction times its own distance came to 7 Hz at
      // most. PJ_CHOIR_MENR1 0: so, as before)
      static const bool kMen = knob("PJ_CHOIR_MENR1", 1) > 0;
      if (kMen) jaw = j2 * (1 - smooth(std::fabs(j2), 0.12, 0.25));
      else if (std::fabs(j2) < 0.2) jaw = j2 * (1 - std::fabs(j2) / 0.2);
    }
    m_.singer().setJaw(jawNow_ = jaw + jawJit_ + openJaw);
    // The level: the seat's; a strong voice +4 dB at f and ff.
    // (and in a file the variant's key row, gmkeys, at the note sung: never reached before
    // 2026-12-03, the choir's keys going to its singers past the ensemble's key gains, so the rows
    // fitted to it had gone to their limits for nothing)
    double rowDb = 0;
    if (keyRows_ && var_) {
      if (rowVar_ != var_) rowVar_ = var_, rowInst_ = findInstrument(var_->name);
      if (const Instrument* in = rowInst_) {
        const int k0 = int(std::floor(noteNow_));
        const double u = noteNow_ - k0, a0 = gmKeyDb(*in, k0);
        rowDb = a0 + (u > 0 ? u * (gmKeyDb(*in, k0 + 1) - a0) : 0);
      }
    }
    const double gain = fastPow(10.0, (levelDb_ + (strong_ ? 4 * smooth(L, 0.7, 0.9) : 0) + V.gainDb + keyTrimDb(noteNow_) + rowDb) / 20);
    SingerModel::Controls c;
    c.f0 = f0;
    c.vowel = vowel;
    double pulse = 1;
    if (pulseAt_ >= 0) {
      const double u = (clock_ - pulseAt_) / pulseLen_;
      if (u >= 1) pulseAt_ = -1;
      else pulse = 1 - pulseDepth_ * 0.5 * (1 - std::cos(2 * M_PI * u));
    }
    c.lung = lung_ * pulse * (1 + 0.025 * wan[2]);
    c.effort = (cStyle == kChoirGospel || cStyle == kChoirBulgarian) ? pitchMul * 0.45 : pitchMul;  // (a high note needs the pressure; Gospel/Bulgarian: chest effort)
    c.breath = std::clamp(breath * (1 + 0.06 * wan[3]), 0.0, 1.0);
    c.vibDepth = vib;
    c.vibRate = (1 + 0.03 * wan[0]) * vibRate_ * (dir ? std::clamp(double(cue_.v[kCueVibRate]), 0.7, 1.4) : 1.0);
    c.gain = gain;
    c.hum = V.hum;
    m_.setControls(c);
    m_.process(out + i, m);
  }
}

// ---- The choir as one voice ----

ChoirModel::ChoirModel(const Instrument& inst) : Tube(inst) {
  static const Calibration cal;
  ens_.reset(new Ensemble(inst, cal, 1, false, nullptr));
}
ChoirModel::~ChoirModel() = default;
void ChoirModel::resetAir() {
  Tube::resetAir();
  ens_->resetAir();
}

void ChoirPlayer::noteOn(int midi, int velocity) {
  m_.ensemble().noteOn(midi, velocity);
  note_ = midi;
  blowing_ = true;
}
void ChoirPlayer::noteOff(int midi) { m_.ensemble().noteOff(midi); }
void ChoirPlayer::setHold(bool h) { m_.ensemble().setHold(h); }
bool ChoirPlayer::setKnob(int k, double x) { return m_.ensemble().instrumentKnob(k, x); }

void ChoirPlayer::render(float* out, int n) {
  Ensemble& e = m_.ensemble();
  e.all(&Performer::setDynamics, dyn_);
  e.all(&Performer::setBreath, breathCtl_);
  e.all(&Performer::setLipRoll, roll_);
  e.all(&Performer::setAir, air_);
  e.all(&Performer::setModWheel, modWheel_);
  e.all(&Performer::setFlutter, flutter_);
  e.render(out, n);
  blowing_ = e.busy();
  // (the Voice applies the choir's level trim: the singers' ensemble does too)
  const float g = float(1 / levelTrim(inst_));
  for (int i = 0; i < n; ++i) out[i] *= g;
}

// ---- The choir's dealing (Ensemble) ----

struct ChoirState {
  const ChoirVariant* var;
  struct Seat {
    int slot, part;
    int wantWho = 0, lastWho = -1;  // (the shared choir: whose key it is to sing; whose it last sang)
    int cur = -1, want = -1;  // the key it sings; the key it is to sing (-1: none)
    double at = 0;            // ... from when
    int vel = 64, body = 0;   // (body: bodyNext's, 0: as vel)
    BodyCourse course;        // (... its course: bodyCourseNext)
    int forKey = -1;          // the key dealt to it (want, or an octave under it: a bass doubling a deep one)
    unsigned press = 0, curPress = 0;  // which stroke of the key it is to sing, and sings (ChoirState::strokes)
    int curWho = 0;           // whose key it sings
    double habit;             // its own lateness (s)
    int lo, hi;               // its own reach
    double x = 0;             // where it stands across the stage (m, from the audience: - left)
  };
  std::vector<Seat> seats;
  // One choir for a file's choir parts (Ensemble::joinChoir): the parts are its clients (the
  // first: this ensemble's own), each with its variant (its vowel, its onsets, how many sing),
  // its level and its fader; its own held keys (a key two hold: sung as the louder's, choirAssign).
  struct Client {
    const ChoirVariant* var;
    float gain;
    float fader;
    float comp = 1;             // its singers' sum evened, as a part's alone is (choirRender)
    int held[128] = {};         // its keys held (their velocities)
    int acc[128] = {};          // ... a held key's accent over its body (bodyNext)
    BodyCourse course[128] = {};  // ... its body's course (bodyCourseNext)
    int sung[128] = {};         // ... its velocity as sung: its line's level and its emphasis (PJ_CHOIR_VELEMPH)
    unsigned press[128] = {};   // ... which stroke of the choir's it was (ChoirState::strokes)
    int ch = -1;                // its channel in the band's notes (setBand)
    double pressAt[128] = {};   // ... when it was pressed (s)
    double joinUntil[128] = {}; // ... a line's key overlapped by its next: let go into it until then (PJ_CHOIR_LINEJOIN)
    // (line: its velocities smoothed, as a key velocity (-1: none yet), at lineAt (s); restFrom: since when it holds
    // nothing; lineParts: the parts singing its line while it sings one key at a time)
    double line = -1, lineAt = -1e9, restFrom = -1e9;
    int past[3] = {-1, -1, -1};  // (its last three moments' velocities, for the line: -1 none)
    double lineFrom = -1, lineDt = 0;  // (the line before this moment, and how long since the last)
    int lineParts = 0;
  };
  std::vector<Client> clients;
  unsigned strokes = 0;       // keys pressed so far, all the parts'
  bool unsung[128] = {};      // (a key no singer was left for: said once)
  std::vector<float> pairW, pairD;  // (choirTune: two notes' pull and where it is, by their keys; < 0: not yet)
  double tune[128] = {};      // each sung note's tuning (c; choirTune)
  bool sounding[128] = {};    // ... the notes it tuned last
  double since[128] = {};     // ... since when (s)
  // The band's pull on each sung note (choirEar): where it is, where it is going, the weight it was
  // heard with, when it was last heard, the band's version then, its share that is other ears',
  // what it was at the last solve; whether the note is being heard.
  double band[128] = {}, bandTo[128] = {}, bandMix[128] = {}, bandAt[128] = {}, share[128] = {}, solved[128] = {};
  unsigned bandVer[128] = {};
  int role = -1;  // (one voice part only: setChoirRole)
  bool heard[128] = {};
  Rng rng{0};  // (seeded in Ensemble::initChoir: Stream::kChoirDeal)
  float gain = 1;
  double rnd() { return rng.unit(); }
  double gauss() { return (rnd() + rnd() + rnd() + rnd() - 2) * 1.73; }
};

void Ensemble::initChoir(const Instrument& inst, const RoomSpec* room, int role, int index, int count) {
  // (a section alone: 24 singers shared over the sections, 4 .. 8 each)
  const int kPer = role < 0 ? std::max(1, int(knob("PJ_CHOIR_N", 4)))
                            : std::clamp(int(knob("PJ_CHOIR_SECTION_N", std::clamp(24 / std::max(1, count), 4, 8))), 1, 16);
  lo_ = inst.lo;
  hi_ = inst.hi;
  choirInst_ = &inst;
  {  // (a copy first: `room` may be this choir's own choirRoomSpec_, at a rebuild)
    const bool has = room != nullptr;
    const RoomSpec copy = has ? *room : RoomSpec{};
    choirRoomSpec_ = copy;
    choirHasRoom_ = has;
  }
  choir_ = std::make_shared<ChoirState>();
  ChoirState& C = *choir_;
  C.var = &choirVariant(inst);
  C.role = role;
  {  // (each choir its own dealing: src/streams.h. Its number is the choirs' own count in this run, not a seat taken:
     // the singers keep their seat numbers and with them their voices; rebuilt by setChoirRole, its number kept)
    static std::atomic<unsigned> nextChoir{0};
    if (choirNumber_ < 0) choirNumber_ = int(nextChoir.fetch_add(1));
    C.rng = Rng(streamSeed(Stream::kChoirDeal, unsigned(choirNumber_)));
  }
  kids_.clear();
  kidCals_.clear();
  kidCals_.emplace_back(new Calibration());
  std::vector<Member> members;
  // Each seat's reach: the part's range less a few semitones at either end (one singer of the part
  // reaches the whole range, the others fall short by 1 .. 4 semitones at the top, 0 .. 3 at the bottom).
  static const int kTopShort[8] = {0, 3, 1, 4, 2, 3, 1, 2}, kLowShort[8] = {0, 2, 1, 3, 0, 2, 1, 3};
  // (the basses: two in four oktavists, down to G1; the others from D2 .. E2)
  static const int kBassLow[8] = {31, 38, 31, 40, 33, 39, 34, 41};
  // Where they stand (from the audience): the usual four blocks on the risers behind the
  // orchestra, two rows, each a continuous gradient of pitch from left to right (SSAA in front,
  // TTBB behind): the first sopranos on the far left (with the first violins: the treble projects
  // most there), the second sopranos (mezzos), then the altos, the second altos anchoring the far
  // right; behind, the tenors left (behind the sopranos), the baritones (first basses), the
  // basses far right (with the cellos and double basses). A row spans the string section's width
  // (24 players in 10.35 m: src/ensemble.cc), its singers evenly apart; within a part the higher
  // reaching ones on the left (the oktavists far right), and a divided part's upper line to its
  // left half (where the held keys are dealt, below). PJ_CHOIR_WIDTH scales it (0: all in the middle). (The rows' depth is
  // not heard: the room places its sources across the stage only.)
  static const int kRowOrder[kChoirParts] = {2, 1, 0, 2, 1, 0};  // bass .. soprano: its place in its row
  static const double width = knob("PJ_CHOIR_WIDTH", 1.0);
  const double gap = 10.35 / std::max(1, 3 * kPer - 1);
  for (int p = 0; p < kChoirParts; ++p) {
    if (role >= 0 ? p != role : !(C.var->parts >> p & 1)) continue;
    // (its singers by reach, the highest first: the left of the block)
    std::vector<int> byReach(kPer);
    for (int i = 0; i < kPer; ++i) byReach[i] = i;
    auto reach = [&](int i) {
      return p == kChoirBass ? kBassLow[i % 8] + kChoirPart[p].hi - kTopShort[i % 8]
                             : 2 * kChoirPart[p].lo + kLowShort[i % 8] - kTopShort[i % 8];
    };
    std::stable_sort(byReach.begin(), byReach.end(), [&](int a, int b) { return reach(a) > reach(b); });
    for (int i = 0; i < kPer; ++i) {
      ChoirState::Seat s;
      s.slot = int(members.size());
      s.part = p;
      s.habit = std::clamp(0.010 * C.gauss(), -0.02, 0.02);
      s.lo = p == kChoirBass ? kBassLow[i % 8] : kChoirPart[p].lo + kLowShort[i % 8];
      s.hi = kChoirPart[p].hi - kTopShort[i % 8];
      const int at = int(std::find(byReach.begin(), byReach.end(), i) - byReach.begin());
      // (a section alone: its block, the index-th of count across the risers' 10.35 m)
      s.x = role >= 0 ? width * 10.35 * ((index * kPer + at + 0.5) / (count * kPer) - 0.5)
                      : width * gap * (kRowOrder[p] * kPer + at - (3 * kPer - 1) / 2.0);
      C.seats.push_back(s);
      members.push_back(Member{&kChoirSeat[p], kidCals_.back().get(), s.x});
    }
  }
  Section s;
  s.ens.reset(new Ensemble(members, false, room));
  s.ens->quiet_ = true;
  s.lo = lo_;
  s.hi = hi_;
  s.gain = float(knob("PJ_CHOIR_GAIN", 0.25) * levelTrim(inst));
  s.stops = true;
  C.clients.assign(1, ChoirState::Client{C.var, s.gain, 1.0f});
  kids_.push_back(std::move(s));
  unsigned seat = takeSeats(unsigned(kids_[0].ens->f_.size()) + (role >= 0 ? 64 * (index + 1) : 0));  // (this render's: src/rng.h)
  for (Slot& f : kids_[0].ens->f_) {
    if (auto* sp = dynamic_cast<SingerPlayer*>(&f.v->player())) {
      sp->setVariant(*C.var);
      sp->vary(++seat + (role >= 0 ? 64 * (index + 1) : 0));  // (each section its own singers)
    }
  }
}

bool Ensemble::choirSings() const { return choir_ && !kids_.empty() && !choirHost_; }

int Ensemble::projectChoir(uint32_t part) {
  if (!choirSings()) return 0;
  Ensemble& e = *kids_[0].ens;
  if (!e.mainRoom()) return 0;
  int n = 0;
  for (size_t i = 0; i < e.f_.size() && i < choir_->seats.size(); ++i) {
    if (!bodiesMove() && !kChoirPart[choir_->seats[i].part].female) continue;  // (the men too since 2026-12-24: "make ... choirs ... movable")
    Tube& m = e.f_[i].v->model();
    if (m.aimed() || m.beamBands() > 0) continue;
    m.beamOn(2, 1500, 1.5, 4000, 4, 0.15, 0, std::abs(m.fs() - 48000) > 1 ? 48000.0 : 0.0);
    if (m.beamBands() <= 0) continue;
    e.f_[i].v->player().projectOn(streamSeed(Stream::kChoirProject, part, uint32_t(i)), bodiesMove() ? 0.04 : 0.0);
    ++n;
  }
  if (n) e.placeParts();
  return n;
}

// The held keys dealt to the parts and their singers (see choir.h).
void Ensemble::choirAssign() {
  ChoirState& C = *choir_;
  const ChoirVariant& V = *C.var;
  static const double kSpread = knob("PJ_CHOIR_SPREAD", 1.0);
  // The keys, folded by octaves into the choir's range (G1 .. C6, kChoirPart's; a section alone: its own).
  int lo = 127, hi = 0;
  for (int p = 0; p < kChoirParts; ++p)
    if (C.role >= 0 ? p == C.role : V.parts >> p & 1) lo = std::min(lo, kChoirPart[p].lo), hi = std::max(hi, kChoirPart[p].hi);
  // (a key a line has gone on from, still held a moment, is let go into its next: PJ_CHOIR_LINEJOIN; a key's
  // velocity as sung, its line's level and its emphasis: PJ_CHOIR_VELEMPH)
  const int ncl = int(C.clients.size());
  int vel[128] = {}, own[128] = {};  // (the loudest client's on each key, and which it is)
  std::vector<std::vector<int>> cvel(size_t(ncl), std::vector<int>(128, 0)), cacc = cvel, cfrom = cvel;  // (each client's own; the key held)
  std::vector<std::vector<const BodyCourse*>> ccrs(size_t(ncl), std::vector<const BodyCourse*>(128, nullptr));
  for (int c = 0; c < ncl; ++c) {
    const ChoirState::Client& cl = C.clients[size_t(c)];
    for (int k = 0; k < 128; ++k)
      if (cl.held[k] > 0 && !(cl.joinUntil[k] > now_)) {
        int f = k;
        while (f < lo) f += 12;
        while (f > hi) f -= 12;
        const int v = cl.sung[k] > 0 ? cl.sung[k] : cl.held[k];
        if (v > cvel[size_t(c)][size_t(f)]) cvel[size_t(c)][size_t(f)] = v, cacc[size_t(c)][size_t(f)] = cl.acc[k], cfrom[size_t(c)][size_t(f)] = k, ccrs[size_t(c)][size_t(f)] = &cl.course[k];
        if (v > vel[f]) own[f] = c;
        vel[f] = std::max(vel[f], v);
      }
  }
  std::vector<int> keys;
  for (int k = lo; k <= hi; ++k)
    if (vel[k] > 0) keys.push_back(k);
  const int n = int(keys.size());
  auto allowedBy = [&](int c, int p, int k) {  // (by the way of client c)
    const ChoirPart& d = kChoirPart[p];
    const ChoirVariant& vk = *C.clients[size_t(c)].var;
    return (vk.parts >> p & 1) && k >= d.lo && k <= d.hi && (d.female || k < vk.menBelow);
  };
  auto easyBy = [&](int c, int p, int k) { return allowedBy(c, p, k) && k >= kChoirPart[p].easyLo && k <= kChoirPart[p].easyHi; };
  auto allowed = [&](int p, int k) { return allowedBy(own[std::clamp(k, 0, 127)], p, k); };  // (the client's whose key it is)
  auto easy = [&](int p, int k) { return easyBy(own[std::clamp(k, 0, 127)], p, k); };
  int seatsOf[kChoirParts] = {};
  for (const ChoirState::Seat& s : C.seats) ++seatsOf[s.part];
  // Each part's keys (indices into keys).
  std::vector<int> pk[kChoirParts];
  // (a chord: the keys idx (ascending) spread over the parts in mask, as below)
  auto deal = [&](const std::vector<int>& idx, unsigned mask) {
    const int m = int(idx.size());
    std::vector<int> cand;
    for (int p = 0; p < kChoirParts; ++p) {
      if (!seatsOf[p] || !(mask >> p & 1)) continue;
      for (int i : idx)
        if (allowed(p, keys[i])) { cand.push_back(p); break; }
    }
    const int nc = int(cand.size());
    auto cost = [&](int p, int ci, int j) {
      if (!allowed(p, keys[idx[j]])) return 1e9;
      const double tp = nc > 1 ? double(ci) / (nc - 1) : 0.5, si = m > 1 ? double(j) / (m - 1) : 0.5;
      return std::fabs(si - tp) + (easy(p, keys[idx[j]]) ? 0 : 0.3);
    };
    std::vector<int> cover(m, 0);
    for (int ci = 0; ci < nc; ++ci) {
      int best = -1;
      double bc = 1e8;
      for (int j = 0; j < m; ++j) {
        const double c = cost(cand[ci], ci, j);
        if (c < bc) bc = c, best = j;
      }
      if (best >= 0) pk[cand[ci]].push_back(idx[best]), ++cover[best];
    }
    // The keys no part chose: the nearest part that can still divide takes each.
    for (int j = 0; j < m; ++j) {
      if (cover[j]) continue;
      int bp = -1;
      double bc = 1e8;
      for (int ci = 0; ci < nc; ++ci) {
        const int p = cand[ci], have = int(pk[p].size());
        if (have >= kChoirPart[p].maxDiv || have >= seatsOf[p]) continue;
        const double c = cost(p, ci, j) + 0.15 * have;
        if (c < bc) bc = c, bp = p;
      }
      if (bp >= 0) pk[bp].push_back(idx[j]), ++cover[j];
    }
  };
  // (a line's keys: its singers do not take an octave above a deep key they do not reach, PJ_CHOIR_LINEUP)
  std::vector<bool> lineKey(n, false);
  int partWho[kChoirParts], partKey[kChoirParts];  // (a part singing a client's line: whose, which key (index))
  std::fill(partWho, partWho + kChoirParts, -1);
  std::fill(partKey, partKey + kChoirParts, -1);
  // Each client singing one key at a time sings it as a line with parts of its own (the owner,
  // 2026-12-06: "the choir man should sing a single line"): in a shared choir another part's chords or runs (a harp's
  // glissandi on the choir pad) do not take its singers, nor a legato overlap make it a chord for a moment (a
  // part at ease on the key joining, a tenor for 80 ms). The other clients' keys are dealt over the parts left.
  // A line keeps its singers: those who began it sing on while each key is at ease for them
  // all (a D5 between F5s not taken by the mezzos too, twice the women, 3-6 dB louder: the owner, 2026-12-06, "choir
  // solist at 12.5 seconds sings a loud note that sticks out"); a key beyond their ease chooses anew. PJ_CHOIR_KEEPLINE.
  if (C.role < 0 && n > 0) {
    static const bool kKeep = knob("PJ_CHOIR_KEEPLINE", 1) > 0;
    std::vector<std::vector<int>> ck(C.clients.size());
    for (int i = 0; i < n; ++i)
      for (int c = 0; c < ncl; ++c)
        if (cvel[size_t(c)][size_t(keys[i])] > 0) ck[size_t(c)].push_back(i);
    unsigned taken = 0;
    std::vector<int> rest;
    for (size_t c = 0; c < ck.size(); ++c) {
      ChoirState::Client& cl = C.clients[c];
      if (ck[c].size() != 1) {
        cl.lineParts = 0;
        rest.insert(rest.end(), ck[c].begin(), ck[c].end());
        continue;
      }
      // (two clients' lines on one key: one line, the first's)
      bool sungBy = false;
      for (int p = 0; p < kChoirParts; ++p) sungBy |= partKey[p] == ck[c][0];
      if (sungBy) { cl.lineParts = 0; continue; }
      const int i = ck[c][0], k = keys[i];
      int parts = 0;
      for (int pass = 0; pass < 2 && !parts; ++pass) {  // (the parts no other line sings first)
        auto ok = [&](int p) { return seatsOf[p] && (pass || !(taken >> p & 1)); };
        const int ci = int(c);
        if (kKeep && cl.lineParts) {
          bool all = true;
          for (int p = 0; p < kChoirParts; ++p)
            if (cl.lineParts >> p & 1) all = all && ok(p) && easyBy(ci, p, k);
          if (all) parts = cl.lineParts;
        }
        if (!parts)
          for (int p = 0; p < kChoirParts; ++p)
            if (ok(p) && easyBy(ci, p, k)) parts |= 1 << p;
        if (!parts) {
          int a = 0;
          for (int p = 0; p < kChoirParts; ++p)
            if (ok(p) && allowedBy(ci, p, k)) a |= 1 << p;
          parts = a;
        }
      }
      for (int p = 0; p < kChoirParts; ++p)
        if (parts >> p & 1) pk[p].push_back(i), partWho[p] = int(c), partKey[p] = i;
      taken |= unsigned(parts);
      lineKey[size_t(i)] = parts != 0;
      cl.lineParts = parts;
    }
    if (!rest.empty()) {
      std::sort(rest.begin(), rest.end());
      rest.erase(std::unique(rest.begin(), rest.end()), rest.end());
      const unsigned freeParts = 0x3fu & ~taken;
      deal(rest, freeParts ? freeParts : 0x3fu);
      // (a key the free parts do not reach: the nearest part that does divides for it, a line's if it must. Until
      // 2026-12-20 such a key was silent, unsaid: a line on the basses and baritones, and a pad's C2 under it)
      for (int i : rest) {
        bool sung = false;
        for (const std::vector<int>& v : pk) sung |= std::find(v.begin(), v.end(), i) != v.end();
        int bp = -1;
        double bc = 1e8;
        for (int p = 0; p < kChoirParts && !sung; ++p) {
          const int have = int(pk[p].size());
          if (!seatsOf[p] || !allowed(p, keys[i]) || have >= kChoirPart[p].maxDiv || have >= seatsOf[p]) continue;
          const double c = std::fabs(keys[i] - 0.5 * (kChoirPart[p].easyLo + kChoirPart[p].easyHi)) / 12 + 0.15 * have + (partWho[p] >= 0 ? 2 : 0);
          if (c < bc) bc = c, bp = p;
        }
        if (bp >= 0) pk[bp].push_back(i);
      }
    }
    for (auto& v : pk) {
      std::sort(v.begin(), v.end());
      v.erase(std::unique(v.begin(), v.end()), v.end());
    }
  } else if (C.role >= 0) {  // (a section alone sings what it is given, divided if it must be)
    for (int i = 0; i < n && i < std::min(kChoirPart[C.role].maxDiv, seatsOf[C.role]); ++i) pk[C.role].push_back(n - 1 - i);
    std::sort(pk[C.role].begin(), pk[C.role].end());
  }
  for (int i = 0; i < n; ++i) {
    bool sung = false;
    for (const std::vector<int>& v : pk) sung |= std::find(v.begin(), v.end(), i) != v.end();
    if (sung || C.unsung[keys[i]]) continue;
    C.unsung[keys[i]] = true;
    std::fprintf(stderr, "choir: key %d not sung: no singer left for it (said once)\n", keys[i]);
  }
  // Within each part: its singers shared evenly over its keys, as few moving as will do; a singer
  // does not take a key beyond its own reach unless no one else of the part can.
  auto enter = [&]() { return std::clamp(0.025 + 0.020 * C.gauss(), 0.0, 0.08); };
  for (int p = 0; p < kChoirParts; ++p) {
    if (!seatsOf[p]) continue;
    const double partAt = 0.008 * C.gauss();
    std::vector<int> who;
    for (int i = 0; i < int(C.seats.size()); ++i)
      if (C.seats[i].part == p) who.push_back(i);
    // (a divided part sings its lines left to right from the highest: its singers taken from the
    // left, its keys from the top)
    std::stable_sort(who.begin(), who.end(), [&](int a, int b) { return C.seats[a].x < C.seats[b].x; });
    std::vector<int> ks(pk[p].rbegin(), pk[p].rend());
    const int nk = int(ks.size());
    std::vector<int> want(nk, nk ? int(who.size()) / nk : 0), have(nk, 0);
    for (int r = 0; nk && r < int(who.size()) % nk; ++r) want[nk - 1 - r] += 1;  // (the spare singers to the lowest lines)
    auto reaches = [&](int i, int k) { return keys[k] >= C.seats[i].lo && keys[k] <= C.seats[i].hi; };
    // (key j to seat s. A part singing a client's line: that client's way and velocity, whoever else holds the key)
    auto whose = [&](int j) { return partWho[p] >= 0 && partKey[p] == ks[j] ? partWho[p] : own[keys[ks[j]]]; };
    auto stroke = [&](int c, int k) { return C.clients[size_t(c)].press[cfrom[size_t(c)][size_t(k)]]; };
    auto give = [&](ChoirState::Seat& s, int j, bool up) {
      const bool fresh = s.want < 0;
      const int k = keys[ks[j]], c = whose(j);
      const int ka = cacc[size_t(c)][size_t(k)];
      s.wantWho = c;
      s.forKey = k;
      s.press = stroke(c, k);
      s.want = k + (up ? 12 : 0);
      s.vel = std::clamp(cvel[size_t(c)][size_t(k)] + int(13 * C.rnd()) - 6 - (up ? 25 : 0), 1, 127);  // (the doubling under them)
      const BodyCourse* kc = ccrs[size_t(c)][size_t(k)];
      s.course = kc && kc->on() ? *kc : BodyCourse{};
      s.body = ka != 0 || s.course.on() ? std::clamp(s.vel - ka, 1, 127) : 0;
      s.at = now_ + std::max(0.0, kSpread * C.clients[size_t(c)].var->spread * ((fresh ? enter() : 0.06 * C.rnd()) + s.habit + partAt));
    };
    std::vector<int> spare;
    for (int i : who) {
      ChoirState::Seat& s = C.seats[i];
      int at = -1;
      for (int j = 0; j < nk; ++j)
        if (s.want == keys[ks[j]]) at = j;
      if (at < 0 || have[at] >= want[at] || !reaches(i, ks[at])) { spare.push_back(i); continue; }
      ++have[at];
      // (its key struck again, or another part's now: until 2026-12-20 it sang on as the first had asked)
      const int c = whose(at);
      if (const unsigned st = stroke(c, s.want); st > s.press) give(s, at, false);
      else s.wantWho = c, s.press = st, s.forKey = s.want;
    }
    std::vector<bool> used(spare.size(), false);
    for (int j = 0; j < nk; ++j)
      for (int pass = 0; pass < 2 && have[j] < want[j]; ++pass)
        for (size_t q = 0; q < spare.size() && have[j] < want[j]; ++q) {
          // (first those who reach it; if none of the part does, the nearest anyway: pass 1, only
          // while the key still has no one)
          // A bass who does not reach a deep key sings it an octave up (doubling the oktavists); in a line not
          // (PJ_CHOIR_LINEUP, 0; 1: as before 2026-12-06): he rests, the line one line, not octaves for its deep notes.
          static const bool kLineUp = knob("PJ_CHOIR_LINEUP", 0) > 0;
          const ChoirState::Seat& sq = C.seats[spare[q]];
          const bool up = pass == 1 && (kLineUp || !lineKey[size_t(ks[j])]) && !reaches(spare[q], ks[j]) && keys[ks[j]] + 12 >= sq.lo && keys[ks[j]] + 12 <= sq.hi &&
                          keys[ks[j]] < 40;
          if (used[q] || (pass == 0 && !reaches(spare[q], ks[j])) || (pass == 1 && have[j] > 0 && !up)) continue;
          used[q] = true;
          ++have[j];
          give(C.seats[spare[q]], j, up);
        }
    for (size_t q = 0; q < spare.size(); ++q) {  // nothing for it: it stops (by breath: 1.5 x as scattered)
      if (used[q]) continue;
      ChoirState::Seat& s = C.seats[spare[q]];
      if (s.want < 0) continue;
      s.want = -1;
      s.at = now_ + kSpread * C.clients[size_t(s.wantWho)].var->spread * std::clamp(0.03 + 0.03 * C.gauss(), 0.0, 0.12);
    }
  }
  // A client of a few singers (a lead voice: ChoirVariant::singers): on its keys only so many
  // sing, shared over them, those most at ease there (the same ones every time); the others rest. (By whose key each
  // seat was dealt: until 2026-12-20 by the pitch alone, and another part's singers on the lead's note or its octave were
  // counted as the lead's, the lead's own silenced for them.)
  for (size_t c = 0; c < C.clients.size(); ++c) {
    const int cap = C.clients[c].var->singers;
    if (cap <= 0) continue;
    std::vector<int> ck;
    for (const ChoirState::Seat& s : C.seats)
      if (s.want >= 0 && s.wantWho == int(c)) ck.push_back(s.forKey);
    std::sort(ck.begin(), ck.end());
    ck.erase(std::unique(ck.begin(), ck.end()), ck.end());
    for (size_t j = 0; j < ck.size(); ++j) {
      const size_t allow = size_t(cap) / ck.size() + (j < size_t(cap) % ck.size() ? 1 : 0);
      std::vector<int> on;
      for (int i = 0; i < int(C.seats.size()); ++i)
        if (C.seats[i].want >= 0 && C.seats[i].wantWho == int(c) && C.seats[i].forKey == ck[j]) on.push_back(i);
      auto ease = [&](int i) {
        const ChoirPart& d = kChoirPart[C.seats[i].part];
        return std::fabs(C.seats[i].want - 0.5 * (d.easyLo + d.easyHi));
      };
      std::stable_sort(on.begin(), on.end(), [&](int a, int b) { return ease(a) < ease(b); });
      for (size_t q = allow; q < on.size(); ++q) {
        C.seats[on[q]].want = -1;
        C.seats[on[q]].at = now_;
      }
    }
  }
}

// The pajupilli intonation for the choir (PJ_JI, PJ_CHOIR_JI; on), tuned by the spectra as the
// organ's (src/organ.cc justTune): each sung note's spectrum its voice's harmonics (falling ~6 dB an
// octave, the band of the first two resonances, ~300 .. 1500 Hz, stronger), every two notes'
// partials within 36 c of each other pulling their interval to where they meet, by the weaker
// one's level (the beating's depth) over the higher harmonic number squared. A note already sounding stays near where it is (at most 3 c
// a change); the new ones are placed together, their mean on equal temperament (joining a chord already sounding,
// its tuning is the reference: PJ_CHOIR_JI_JOIN). At most +-25 c.
void Ensemble::setChoirStyle(int style) { globalChoirStyle() = std::clamp(style, int(kChoirPlain), int(kChoirGeorgian)); }

namespace {
// (choirEar) As the winds' ear (src/windear.cc, whose constants are its own: a change there looked at here too): the pull followed by its weight w as w / (w + kHalf), nothing
// heard under kFloor (healing to 0 c in kHealTau); heard again every kEvery and when the band
// changes; a change under kLetBe let be; the voice moving at most kSlew c/s, no change quicker
// than kQuickest s (a singer's ear and larynx: about as quick as the lips).
constexpr double kChHalf = 0.0005, kChFloor = 3e-4, kChHealTau = 3.0, kChEvery = 0.05;
constexpr double kChSlew = 200, kChQuickest = 0.1, kChLetBe = 3;
}  // namespace

void Ensemble::choirTune() {
  ChoirState& C = *choir_;
  const int cStyle = activeChoirStyle();
  static const bool kChoirJi = knob("PJ_CHOIR_JI", 1) != 0;
  const bool kGeorgian = cStyle == kChoirGeorgian;
  const bool kOn = ji_ && !tunedToMaqam() && cStyle != kChoirBulgarian && !kGeorgian && kChoirJi;
  const bool ear = listens();
  if (!kOn) {  // (no JI pull: Georgian scale table, band pull, or tempered)
    if (kGeorgian) {
      // Equidistant 7-step Georgian scale (1200/7 = 171.43 c) relative to 12-TET from the piece's tonic (PJ_CHOIR_ROOT:
      // a pitch class of one's own); the minor second the 2nd step, the tritone the 5th (until 2026-12-20 both tempered,
      // and the root C in every piece):
      static constexpr double kGeo[12] = {0.0, +71.4, -28.6, +42.9, -57.1, +14.3, +85.7, -14.3, +57.1, -42.9, +28.6, -71.4};
      static const int kAsked = int(knob("PJ_CHOIR_ROOT", -1));
      const int root = kAsked >= 0 ? kAsked % 12 : std::max(0, SongClock::get().tonic);
      for (int k = 0; k < 128; ++k) C.tune[k] = kGeo[((k - root) % 12 + 12) % 12];
    } else if (ear) {
      for (int k = 0; k < 128; ++k) C.tune[k] = C.heard[k] ? C.band[k] : 0.0;
    } else {
      std::fill(C.tune, C.tune + 128, 0.0);  // (tempered: not what the last way of tuning left)
    }
    for (int k = 0; k < 128; ++k) C.solved[k] = ear && C.heard[k] ? C.band[k] : 0.0, C.sounding[k] = false;
    if (std::getenv("PJ_CHOIR_TUNEDBG")) {
      std::string d = "choir tune:";
      for (const ChoirState::Seat& s : C.seats)
        if (s.want >= 0) d += strf(" %d %+.1f", s.want, C.tune[s.want]);
      say(stderr, "%s\n", d.c_str());
    }
    return;
  }
  // (By ear, each note's "equal temperament" is its band pull b: a new note anchored on it, a
  // sounding one where it was, moved as its pull has moved since the last solve.)
  auto pull = [&](int k) { return ear && C.heard[k] ? C.band[k] : 0.0; };
  int note[64], n = 0;
  bool was[64];
  for (const ChoirState::Seat& s : C.seats) {
    if (s.want < 0) continue;
    bool dup = false;
    for (int i = 0; i < n; ++i) dup |= note[i] == s.want;
    if (!dup && n < 64) note[n++] = s.want;
  }
  std::sort(note, note + n);
  // (a note is placed while young, its first 150 ms: a chord struck together placed together)
  bool now[128] = {};
  for (int i = 0; i < n; ++i) {
    now[note[i]] = true;
    if (!C.sounding[note[i]]) C.since[note[i]] = now_;
    was[i] = now_ - C.since[note[i]] > 0.15;
  }
  std::copy(now, now + 128, C.sounding);
  if (n == 0) return;
  // Two notes' pull on each other (its weight, where it is (c)), by their keys: from their spectra ((log2 of the
  // partial's frequency, level), normalised to their power), once for each pair.
  if (C.pairW.empty()) C.pairW.assign(128 * 128, -1.0f), C.pairD.assign(128 * 128, 0.0f);
  auto pairOf = [&](int lo, int hi, double* w, double* d) {
    float &pw = C.pairW[size_t(lo * 128 + hi)], &pd = C.pairD[size_t(lo * 128 + hi)];
    if (pw < 0) {
      auto spectrum = [](int note) {
        std::vector<std::pair<double, double>> sp;
        const double f0 = 440 * std::exp2((note - 69) / 12.0);
        double p2 = 0;
        for (int k = 1; k <= 24 && k * f0 < 5000; ++k) {
          const double band = std::log2(k * f0 / 700);
          const double wk = (1.0 / k) * (1 + 2 * std::exp(-band * band / 0.8));
          sp.push_back({std::log2(double(k)), wk});
          p2 += wk * wk;
        }
        for (auto& q : sp) q.second /= std::sqrt(p2);
        return sp;
      };
      const auto a = spectrum(lo), b = spectrum(hi);
      double sw = 0, sd = 0;
      for (const auto& p : a)
        for (const auto& q : b) {
          const double delta = 1200 * (q.first + (hi - lo) / 12.0 - p.first);
          if (std::fabs(delta) > 36) continue;
          // (the beating's depth, the weaker partial's level; the higher the partials, the less
          // the ear tunes by them, unresolved: / the higher harmonic number squared)
          const double kq = std::max(std::exp2(p.first), std::exp2(q.first));
          const double ww = std::min(p.second, q.second) * std::exp(-(delta / 20) * (delta / 20)) / (kq * kq);
          sw += ww;
          sd -= ww * delta;
        }
      pw = float(sw), pd = sw < 1e-6 ? 0.0f : float(sd / sw);
    }
    *w = pw, *d = pd;
  };
  static const double kLim = knob("PJ_CHOIR_JI_LIM", 25);
  double A[64][64] = {}, b[64] = {}, c[64];
  int ny = 0;
  for (int i = 0; i < n; ++i) ny += !was[i];
  for (int i = 0; i < n; ++i) {
    const int k = note[i];
    const double l = was[i] ? 1.0 : 0.005, a = was[i] ? C.tune[k] + pull(k) - C.solved[k] : pull(k);
    A[i][i] += l;
    b[i] += l * a;
  }
  if (ny > 0) {
    // (the young's mean on their pulls' mean: kMean (sum c / ny - mean b)^2. 4 for a chord struck together; notes
    // joining one that sounds have its tuning for a reference: PJ_CHOIR_JI_JOIN, 0.02, under the intervals' own pulls
    // (0.02 .. 0.2); with 4, as until 2026-12-20, a lone voice joining a held chord was sung tempered against it. The band
    // heard on it (its ear's weight over the floor) holds it as before.)
    static const double kJoin = knob("PJ_CHOIR_JI_JOIN", 0.02);
    double kMean = ny < n ? kJoin : 4.0;
    for (int i = 0; i < n; ++i)
      if (!was[i] && ear && C.heard[note[i]] && C.bandMix[note[i]] >= kChFloor) kMean = 4.0;
    double mb = 0;
    for (int i = 0; i < n; ++i)
      if (!was[i]) mb += pull(note[i]);
    mb /= ny;
    for (int i = 0; i < n; ++i) {
      if (was[i]) continue;
      b[i] += kMean / ny * mb;
      for (int j = 0; j < n; ++j)
        if (!was[j]) A[i][j] += kMean / (double(ny) * ny);
    }
  }
  for (int i = 0; i < n; ++i)
    for (int j = i + 1; j < n; ++j) {
      double sw, d;
      pairOf(note[i], note[j], &sw, &d);
      if (sw < 1e-6) continue;
      static const double kW = knob("PJ_CHOIR_JI_W", 4);
      sw *= kW;
      A[i][i] += sw; A[j][j] += sw; A[i][j] -= sw; A[j][i] -= sw;
      b[j] += sw * d; b[i] -= sw * d;
    }
  for (int k = 0; k < n; ++k)
    for (int r = k + 1; r < n; ++r) {
      const double f = A[r][k] / A[k][k];
      for (int cc = k; cc < n; ++cc) A[r][cc] -= f * A[k][cc];
      b[r] -= f * b[k];
    }
  for (int k = n - 1; k >= 0; --k) {
    double v = b[k];
    for (int jj = k + 1; jj < n; ++jj) v -= A[k][jj] * c[jj];
    c[k] = std::clamp(v / A[k][k], -kLim, kLim);
  }
  for (int i = 0; i < n; ++i) {
    double t = c[i];
    const int k = note[i];
    if (was[i]) {
      const double at = C.tune[k] + pull(k) - C.solved[k];
      t = std::clamp(t, at - 3, at + 3);
    }
    C.tune[k] = t;
    C.solved[k] = pull(k);
  }
  if (std::getenv("PJ_CHOIR_TUNEDBG")) {
    std::string d = "choir tune:";
    for (int i = 0; i < n; ++i) d += strf(" %d %+.1f", note[i], C.tune[note[i]]);
    say(stderr, "%s\n", d.c_str());
  }
}

void Ensemble::choirOn(int key, int velocity) {
  // (the interval's trim on the velocity as sung, after the line: through the line its share was PJ_CHOIR_VELEMPH's,
  // and a slurred key's none; measured 2026-12-11)
  const double ivDb = sectionTrimDb(key);
  const int acc = bodyNow_ > 0 ? velocity - bodyNow_ : 0;  // (bodyNext: the accent the attack's)
  const BodyCourse* crs = bodyNow_ > 0 && courseNow_.on() ? &courseNow_ : nullptr;  // (... its course)
  if (choirHost_) { choirHost_->choirKey(choirClient_, key, velocity, acc, crs, ivDb); return; }
  choirKey(0, key, velocity, acc, crs, ivDb);
}

void Ensemble::choirOff(int key) {
  sectionTrimOff(key);
  if (choirHost_) { choirHost_->choirKey(choirClient_, key, 0); return; }
  choirKey(0, key, 0);
}

// A client's key down (velocity > 0) or up, on the choir it sings in.
void Ensemble::choirKey(int who, int key, int velocity, int acc, const BodyCourse* course, double ivDb) {
  key = std::clamp(key, 0, 127);
  ChoirState& C = *choir_;
  if (who < 0 || who >= int(C.clients.size())) return;
  ChoirState::Client& cl = C.clients[size_t(who)];
  int& h = cl.held[key];
  if (velocity > 0) {
    // (beyond the choir's range: choirAssign folds it by octaves)
    int lo = 127, hi = 0;
    for (int p = 0; p < kChoirParts; ++p)
      if (C.role >= 0 ? p == C.role : C.var->parts >> p & 1) lo = std::min(lo, kChoirPart[p].lo), hi = std::max(hi, kChoirPart[p].hi);
    if (key < lo || key > hi) compassNote(Compass::kFolded, key, lo, hi);
    // A line's key overlapped by its next (written legato: the old key let go a little after the new one is pressed)
    // is the line going on, not a chord for a moment: the old key is let go into the new one while it lasts, up to
    // PJ_CHOIR_LINEJOIN s; held longer, it is a voice of its own again (choirRender). Only a line's (one key held,
    // pressed a while ago: not a chord's keys coming in one by one). 0: as before 2026-12-06.
    static const double kJoin = knob("PJ_CHOIR_LINEJOIN", 0.3);
    int others = 0, older = -1;
    for (int k = 0; k < 128; ++k)
      if (k != key && cl.held[k] > 0 && !(cl.joinUntil[k] > now_)) ++others, older = k;
    if (kJoin > 0 && C.role < 0 && others == 1 && now_ - cl.pressAt[older] > 0.1) cl.joinUntil[older] = now_ + kJoin;
    // The velocity: the part's line and the note's emphasis over it (PJ_CHOIR_VELEMPH; the owner, 2026-12-06: "the
    // notes might be moderately emphasized based on the velocities or the arc might be guided by them"). The line is
    // where the velocities go, not each one: the middle of this key's and the two before (a rising or falling run
    // passes a note late, a note standing out does not move it), glided to over PJ_CHOIR_VELTAU s; a phrase after a
    // rest of 1.5 s or more begins at its own. A key's excess over the line, at most PJ_CHOIR_VELMAX steps, is
    // kept at the share PJ_CHOIR_VELEMPH: a little more breath for the note (the lungs: its pressure, and with it its
    // level and brightness), not a level of its own. Measured on one bass line (F2 .. C#3, the room's sound): a key 40
    // over its neighbours +2.5 dB (as written +11), 30 under -2 dB (-8); a crescendo 50 .. 120 over eight notes still
    // ~11 dB. All read on the note's held level (its body: the director's accent of its attack over it, PJ_VELBODY,
    // kept as it was). (In -play the director has mostly read a held part's velocities already, src/velline.h: its
    // line in the part's level, its keys the line's usual and their accents.) < 0: each key at its own velocity, as
    // before 2026-12-06 ("off" and "no" too; 0 is the line alone, no emphasis).
    static const double kEmph = [] {
      const char* e = std::getenv("PJ_CHOIR_VELEMPH");
      return e && (std::strcmp(e, "off") == 0 || std::strcmp(e, "no") == 0 || std::strcmp(e, "false") == 0) ? -1.0 : knob("PJ_CHOIR_VELEMPH", 0.25);
    }();
    static const double kTau = knob("PJ_CHOIR_VELTAU", 1.0), kMax = knob("PJ_CHOIR_VELMAX", 32);
    cl.sung[key] = 0;
    if (kEmph >= 0) {
      // (read on the note's held level, its body: the director's accent of the attack over it, PJ_VELBODY, as it was)
      const int body = std::clamp(velocity - acc, 1, 127);
      const bool fresh = cl.line < 0 || (others == 0 && now_ - cl.restFrom > 1.5);
      if (now_ - cl.lineAt > 0.03) {  // a new moment of the line (its velocities kept 6 s at most)
        if (fresh || now_ - cl.lineAt > 6) cl.past[0] = cl.past[1] = cl.past[2] = -1;
        cl.lineFrom = cl.past[2] < 0 ? -1 : cl.line;
        cl.lineDt = now_ - cl.lineAt;
        cl.lineAt = now_;
        cl.past[0] = cl.past[1], cl.past[1] = cl.past[2], cl.past[2] = body;
      } else {
        cl.past[2] = std::max(cl.past[2], body);  // (a chord's keys, coming in together: its loudest)
      }
      const int c = cl.past[2], b = cl.past[1] < 0 ? c : cl.past[1], a = cl.past[0] < 0 ? b : cl.past[0];
      const int mid = std::max(std::min(a, b), std::min(std::max(a, b), c));
      cl.line = cl.lineFrom < 0 ? mid : cl.lineFrom + (1 - std::exp(-cl.lineDt / std::max(0.05, kTau))) * (mid - cl.lineFrom);
      const double over = std::clamp(body - cl.line, -kMax, kMax);
      cl.sung[key] = velocityByDb(std::clamp(int(std::lround(cl.line + kEmph * over)) + acc, 1, 127), ivDb);
      if (static const bool kTrace = std::getenv("PJ_CHOIR_TRACE") != nullptr; kTrace)
        std::fprintf(stderr, "choir %.3f s: client %d key %d vel %d: line %.1f, sung %d\n", now_, who, key, velocity, cl.line, cl.sung[key]);
    }
    cl.pressAt[key] = now_;
    cl.press[key] = ++C.strokes;
    cl.joinUntil[key] = 0;
    h = std::clamp(kEmph >= 0 ? velocity : velocityByDb(velocity, ivDb), 1, 127);
    cl.acc[key] = acc;
    cl.course[key] = course ? *course : BodyCourse{};
  } else {
    if (h == 0) return;
    h = 0;
    cl.joinUntil[key] = 0;
    bool any = false;
    for (int k = 0; k < 128; ++k) any |= cl.held[k] > 0;
    if (!any) cl.restFrom = now_;
  }
  choirAssign();
  choirTune();
}

// (-play) The file's choir parts are one choir: this part's keys are sung by `host`'s singers,
// its own way (its variant: the aahs, the oohs, the pad, the lead voice's few), at its own
// level; its own singers go home. Not a choir in sections (setChoirRole).
bool Ensemble::wholeChoir() const { return choir_ && choir_->role < 0 && !choirHost_ && !kids_.empty(); }

void Ensemble::joinChoir(Ensemble& host) {
  if (&host == this || !wholeChoir() || !host.wholeChoir()) return;
  choirClient_ = int(host.choir_->clients.size());
  host.choir_->clients.push_back(ChoirState::Client{choir_->var, kids_[0].gain, 1.0f});
  choirHost_ = &host;
  host.kids_[0].ens->mixFixed_ = true;  // (each part's singers evened by themselves: choirRender)
  kids_.clear();
}

// The lead singer's place: the seat nearest the middle of the stage.
void Ensemble::setLeadFeed(std::function<void(float*, int)> f, double at, float near, std::function<bool(double*, double*)> pose,
                           std::function<const float*()> chest) {
  if (!choir_ || kids_.empty() || choir_->seats.empty()) return;
  double half = 0;
  for (const ChoirState::Seat& s : choir_->seats) half = std::max(half, std::fabs(double(s.x)));
  const double want = at * half;
  const ChoirState::Seat* mid = &choir_->seats[0];
  for (const ChoirState::Seat& s : choir_->seats)
    if (std::fabs(s.x - want) < std::fabs(mid->x - want)) mid = &s;
  if (std::getenv("PJ_SINGER_TRACE")) {
    std::fprintf(stderr, "singer seat: x %.2f m (stage half width %.2f m); seats at", mid->x, half);
    for (const ChoirState::Seat& q : choir_->seats) std::fprintf(stderr, " %.2f", q.x);
    std::fprintf(stderr, "\n");
  }
  // The singer's ring a little upwards into the room (Tube::ringOn; the owner, 2026-12-08: "could the head resonance
  // be projected slightly more upwards into the space than the rest of the sound"): the band where the ring is
  // (PJ_SINGER_RING_HZ, 2800, of quality PJ_SINGER_RING_Q, 1.4: about 1.9 to 3.9 kHz) a beam (PJ_SINGER_RING_ORDER, 2)
  // aimed PJ_SINGER_RING_UP degrees over the horizontal (20; 0: the whole voice all round as before), the rest of the
  // voice as it was. (The owner, of Après un rêve with 12 and with 30 degrees: "let's put it in between at 20 degrees up".)
  static const double kRingUp = knob("PJ_SINGER_RING_UP", 20), kRingOrder = knob("PJ_SINGER_RING_ORDER", 2);
  // (the stage's very middle has no seat: a singer alone there stands beside the seat nearest it (Tube::ringPlace). Heard
  // from the seats either side, half and half, as before 2026-12-31 (PJ_SINGER_ONE_PLACE=0, or with no ring), the two
  // comb the voice: one sound over two paths 0.25 ms apart to each microphone, a notch at 2 kHz. PJ_SINGER_ONE_DB, -2.4:
  // as loud in the mix as from the two)
  static const bool kOnePlace = knob("PJ_SINGER_ONE_PLACE", 1) > 0;
  static const double kOneDb = knob("PJ_SINGER_ONE_DB", -2.4);
  const bool placed = kOnePlace && at == 0 && kRingUp != 0 && kids_[0].ens->mainRoom();
  int slot2 = -1;
  if (at == 0 && !placed && std::fabs(mid->x) > 0.05)
    for (const ChoirState::Seat& q : choir_->seats)
      if (q.slot != mid->slot && std::fabs(q.x + mid->x) < 0.02) { slot2 = q.slot; break; }
  static const double kRingHz = knob("PJ_SINGER_RING_HZ", 2800), kRingQ = knob("PJ_SINGER_RING_Q", 1.4);
  // The mouth's highs ahead (SingerDesign.md 11.5: "the lows fill the room, the highs go where the singer faces",
  // "dry consonants on wet vowels"): the voice over PJ_SINGER_AIR_HZ (0: all round, the default; 3500 tried) apart
  // from the ring a beam of order PJ_SINGER_AIR_ORDER (1.5: 9 dB down to the side, nothing behind) straight ahead;
  // the split is a one-pole's, the lobe growing with the frequency. On the axis the voice is as practised.
  // Off: measured 2026-12-09, it changes the sound by 0.1 dB and the room's tail after a word not at all. The room
  // holds a beamed part's early energy and its share of the reverberant field to the all-round sound's at its
  // first pose (Room::setParts' norm, partRev), so a beam that never turns is the same voice with its early paths
  // weighed a little differently. It is for the singer's turn and nod (line row 24), when they move the parts.
  static const double kAirHz = knob("PJ_SINGER_AIR_HZ", 0), kAirOrder = knob("PJ_SINGER_AIR_ORDER", 1.5);
  if (kRingUp != 0 && kids_[0].ens->mainRoom()) {
    Ensemble& e = *kids_[0].ens;
    e.model(mid->slot).ringOn(kRingHz, kRingQ, kRingOrder, kRingUp * M_PI / 180, kAirHz, kAirOrder);
    if (slot2 >= 0) e.model(slot2).ringOn(kRingHz, kRingQ, kRingOrder, kRingUp * M_PI / 180, kAirHz, kAirOrder);
    // (the chest a radiator of its own, PJ_SINGER_CHEST_BELOW, 0.28 m under the mouth: the breastbone; SingerDesign.md 11.5)
    if (chest) {
      static const double kBelow = knob("PJ_SINGER_CHEST_BELOW", 0.28);
      e.model(mid->slot).ringChestOn(kBelow);
      if (slot2 >= 0) e.model(slot2).ringChestOn(kBelow);
    }
    if (placed) e.model(mid->slot).ringPlace(want - mid->x);
    e.placeParts();
  }
  if (std::getenv("PJ_SINGER_TRACE")) std::fprintf(stderr, "singer seat: slot %d ring %d, slot2 %d ring %d\n", mid->slot, int(kids_[0].ens->model(mid->slot).ringed()), slot2, slot2 >= 0 ? int(kids_[0].ens->model(slot2).ringed()) : -1);
  kids_[0].ens->setFeed(mid->slot, std::move(f), near, slot2, placed ? float(std::pow(10.0, kOneDb / 20)) : 1.0f);
  kids_[0].ens->feedPose_ = std::move(pose);
  kids_[0].ens->feedChest_ = std::move(chest);
}

bool Ensemble::sharedPart() const { return share_ || choirHost_ || (choir_ && choir_->clients.size() > 1); }

void Ensemble::choirFader(float g) {
  if (choirHost_ && choirClient_ < int(choirHost_->choir_->clients.size())) choirHost_->choir_->clients[choirClient_].fader = g;
  else if (choir_ && !choir_->clients.empty()) choir_->clients[0].fader = g;
}

void Ensemble::choirBand(int self) {
  if (!choir_) return;
  ChoirState& C = choirHost_ ? *choirHost_->choir_ : *choir_;
  const size_t c = choirHost_ ? size_t(choirClient_) : 0;
  if (c < C.clients.size()) C.clients[c].ch = self;
}

void Ensemble::setChoirRole(int part, int index, int count) {
  if (!choir_ || !choirInst_) return;
  if (choirHost_ || choir_->clients.size() > 1) {  // (its singers are other parts' too: rebuilt, those would be silent)
    std::fprintf(stderr, "choir: a part of a shared choir is not made a section\n");
    return;
  }
  part = std::clamp(part, 0, kChoirParts - 1);
  const SoundingSet* band = band_;
  const RoomSpec keep = choirRoomSpec_;
  initChoir(*choirInst_, choirHasRoom_ ? &keep : nullptr, part, index, count);
  band_ = band;
}

bool Ensemble::choirEar(double dt) {
  ChoirState& C = *choir_;
  bool want[128] = {}, moved = false;
  int chOf[128];  // (the channel whose note it is: a joined part's is not the host's)
  for (const ChoirState::Seat& s : C.seats)
    if (s.want >= 0) want[s.want] = true, chOf[s.want] = C.clients[size_t(s.wantWho)].ch;
  auto hear = [&](int k, double* w, double* share) {
    const int mine = self_;
    if (chOf[k] >= 0) self_ = chOf[k];
    const double p = bandHear(0, k, w, share);
    self_ = mine;
    return p;
  };
  for (int k = 0; k < 128; ++k) {
    if (!want[k]) { C.heard[k] = false; continue; }
    double w;
    if (!C.heard[k]) {  // (a new note: heard at once, sung there from its start)
      const double p = hear(k, &w, &C.share[k]);
      C.band[k] = C.bandTo[k] = std::clamp(p * w / (w + kChHalf), -earLim_, earLim_);
      C.bandMix[k] = w;
      C.bandAt[k] = now_;
      C.bandVer[k] = band_->version();
      C.heard[k] = true;
      if (earLog_)
        say(stderr, "choir ear: t=%.3f ch %d note %d pull %+.1f c (w %.5f) -> %+.1f c\n", band_->now(), self_, k, p, w, C.band[k]);
      moved = true;
      continue;
    }
    if (band_->version() != C.bandVer[k] || now_ - C.bandAt[k] > kChEvery) {
      C.bandVer[k] = band_->version();
      C.bandAt[k] = now_;
      const double to = std::clamp(hear(k, &w, &C.share[k]) * w / (w + kChHalf), -earLim_, earLim_);
      C.bandMix[k] = w;
      if (w >= kChFloor && std::fabs(to - C.bandTo[k]) >= kChLetBe) C.bandTo[k] = to;
    }
    if (band_->drift() != 0 && C.share[k] > 0) {  // (the ears' common healing, SoundingSet::drift)
      const double move = band_->drift() * C.share[k] * dt;
      C.band[k] = std::clamp(C.band[k] + move, -earLim_, earLim_);
      C.bandTo[k] = std::clamp(C.bandTo[k] + move, -earLim_, earLim_);
    }
    const double d = C.bandTo[k] - C.band[k];
    if (C.bandMix[k] < kChFloor) {
      C.band[k] -= C.band[k] * std::min(1.0, dt / kChHealTau);
      if (std::fabs(C.bandTo[k]) >= kChLetBe) C.bandTo[k] = 0;
    } else if (d != 0) {
      const double step = std::min(kChSlew, std::max(std::fabs(d) / kChQuickest, 10.0)) * dt;
      C.band[k] = std::fabs(d) <= step ? C.bandTo[k] : C.band[k] + std::copysign(step, d);
    }
    if (std::fabs(C.band[k] - C.solved[k]) >= 1) moved = true;
  }
  return moved;
}

double Ensemble::choirKey(int key, bool share) const {
  if (choirHost_) return choirHost_->choirKey(key, share);  // (the choir it sings in)
  const ChoirState& C = *choir_;
  if (!C.heard[key]) return 0;
  return share ? C.share[key] : C.tune[key];
}

void Ensemble::choirRender(float* left, float* right, int n) {
  if (choirHost_) {  // (its keys are sung in the host's choir, heard there)
    std::fill(left, left + n, 0.0f);
    std::fill(right, right + n, 0.0f);
    return;
  }
  if (listens() && choirEar(n / 48000.0)) choirTune();
  {  // (a line's overlapped key held past PJ_CHOIR_LINEJOIN: a voice of its own after all)
    bool back = false;
    for (ChoirState::Client& cl : choir_->clients)
      for (int k = 0; k < 128; ++k)
        if (cl.joinUntil[k] > 0 && cl.joinUntil[k] <= now_) cl.joinUntil[k] = 0, back |= cl.held[k] > 0;
    if (back) { choirAssign(); choirTune(); }
  }
  Ensemble& kid = *kids_[0].ens;
  // (a shared choir: each singer at its client's level, the part's fader its singers' own)
  const bool shared = choir_->clients.size() > 1;
  const float g = shared ? 1.0f : kids_[0].gain;
  // Each client's singers are evened to one singer's power, 1 / sqrt(how many sing for it), down in ~40 ms and back up in
  // ~2 s, as Ensemble::render evens a part's that has the choir to itself: a part is as loud in a shared choir as alone,
  // which the file's balance was written for, however few it has. (Until 2026-12-20 evened over all the singers of all the
  // parts together, and turned up by the whole choir over its own: near it while all sang, up to 3 dB loud beside few.)
  // PJ_CHOIR_SHARE_COMP: the share of it (1; 0: evened over all of them).
  if (shared) {
    static const double kComp = knob("PJ_CHOIR_SHARE_COMP", 1.0);
    std::vector<int> has(choir_->clients.size(), 0);
    int all = 0;
    for (const ChoirState::Seat& t : choir_->seats)
      if (t.lastWho >= 0 && kid.f_[t.slot].v->player().busy()) ++has[size_t(t.lastWho)], ++all;
    for (size_t c = 0; c < has.size(); ++c) {
      float& mix = choir_->clients[c].comp;
      const double to = has[c] > 0 ? std::pow(double(has[c]), -0.5 * kComp) * std::pow(double(all), -0.5 * (1 - kComp)) : 1.0;
      mix += float(1 - std::exp(-n * (to < mix ? 0.0005 : 1e-5))) * float(to - mix);
    }
  }
  hitL_.resize(n);
  hitR_.resize(n);
  for (int done = 0; done < n;) {
    for (ChoirState::Seat& s : choir_->seats) {
      if (shared && s.lastWho >= 0)
        kid.f_[s.slot].sg = choir_->clients[s.lastWho].gain * choir_->clients[s.lastWho].fader * choir_->clients[s.lastWho].comp;
      if (s.want >= 0 && s.want == s.cur) {
        // The key it sings struck again: let go at once and begun anew, a moment's breath between (PJ_CHOIR_RESTRIKE s;
        // < 0: sung on, as until 2026-12-20, when a key let go and struck within the singers' ~30 ms of stopping was
        // never sung again). Another part's now, held since before: only its way and its level.
        static const double kAgain = knob("PJ_CHOIR_RESTRIKE", 0.03);
        if (s.press > s.curPress && kAgain >= 0) {
          kid.drive(s.slot, s.cur, 0, false);
          s.cur = -1;
          s.at = std::max(s.at, now_ + kAgain * (0.6 + 0.8 * choir_->rnd()));  // (not all at one moment)
          continue;
        }
        s.curPress = s.press;
        if (shared && s.curWho != s.wantWho) {
          if (auto* sp = dynamic_cast<SingerPlayer*>(&kid.f_[s.slot].v->player())) sp->setVariant(*choir_->clients[s.wantWho].var);
          s.lastWho = s.wantWho;
        }
        s.curWho = s.wantWho;
      }
      if (s.want == s.cur || now_ < s.at) continue;
      if (shared && s.want >= 0) {  // the way of the client whose key it takes
        const ChoirState::Client& c = choir_->clients[s.wantWho];
        if (auto* sp = dynamic_cast<SingerPlayer*>(&kid.f_[s.slot].v->player())) sp->setVariant(*c.var);
        kid.f_[s.slot].sg = c.gain * c.fader * c.comp;
        s.lastWho = s.wantWho;
      }
      // To its new key before it leaves the old one: a slur.
      if (auto* sp = dynamic_cast<SingerPlayer*>(&kid.f_[s.slot].v->player())) sp->setKeyRows(velGain_);
      if (static const bool kTrace = std::getenv("PJ_CHOIR_TRACE") != nullptr; kTrace)
        std::fprintf(stderr, "choir %.3f s: slot %d seat %d (%s) %d -> %d vel %d body %d\n", now_, s.slot, int(dynamic_cast<const SingerModel&>(kid.model(s.slot)).seat), kChoirPart[s.part].name, s.cur,
                     s.want, s.vel, s.body);
      if (s.want >= 0) kid.drive(s.slot, s.want, s.vel, true, s.body, &s.course);
      if (s.cur >= 0) kid.drive(s.slot, s.cur, 0, false);
      s.cur = s.want;
      if (s.want >= 0) s.curPress = s.press, s.curWho = s.wantWho;
    }
    for (ChoirState::Seat& s : choir_->seats)
      if (s.cur >= 0) kid.f_[s.slot].v->player().setTuning(choir_->tune[s.cur]);
    const int m = std::min(n - done, 128);
    kid.render(hitL_.data(), hitR_.data(), m);
    for (int i = 0; i < m; ++i) {
      left[done + i] = g * hitL_[i];
      right[done + i] = g * hitR_[i];
    }
    now_ += m / 48000.0;
    done += m;
  }
}

}  // namespace pajupilli
