#include "reedplayer.h"
#include "learningbare.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <set>
#include <string>
#include <utility>

#include "calibrate.h"
#include "director.h"
#include "iqa.h"
#include "knob.h"
#include "popmode.h"
#include "slurs.h"
#include "songclock.h"
#include "vmath.h"
#include "maqam.h"

namespace pajupilli {

ReedPlayer::ReedPlayer(Reed& r) : WindPlayer(r), reed_(r) {
  kDynP_ = knob("PJ_REEDDYNP", 0.7);    // breath: x2 from pp to ff
  kDynLip_ = knob("PJ_REEDDYNLIP", 0.3);  // louder: the lips give a little
  // A reed player's dynamics are the bite more than the breath (weaknesses.md 2.2, 2026-12-04). Past the
  // point where the reed beats, more breath only shuts it for longer (the oboe's B4, breath x1 -> x2: the
  // reed closed 8 -> 52 % of the cycle, the level within ~1 dB), and firmer lips close the rest opening
  // (lip^-0.6) as they stiffen the reed (lip^0.5, src/reed.cc), so the closing pressure, which a beating
  // reed's loudness follows, hardly moves. Softer, the player bites: the rest opening smaller and the
  // breath down with it (their ratio kept: the same state of the reed, smaller); louder, the lips open
  // and the breath follows. Measured dry, no velocity gain, velocity 30 -> 110: the tenor 1.2 -> 7.3 dB,
  // the alto 1.6 -> 7.3, the bassoon 2.0 -> 6.8. And softer, the lower lip
  // lies on more of the reed and damps it (toward the saxophonist's subtone): the tenor's and the alto's
  // centroid from v30 to v110 x1.05 / x1.12 -> x1.25 / x1.23, the bassoon x1.01 -> x1.33. Every reed so
  // calibrated holds all its notes; tools/reedcheck.py (six velocities, slurs) on these: 77 -> 72 notes
  // more than 20 c off (the saxophones, the clarinet, the bassoon). Not yet the oboe: with 1 and 2 it
  // went 2.0 -> 3.5 dB, centroid x1.10 -> x1.13, but its practised slurs (src/slur_data.h) settled in
  // 184 ms for nine in ten (89 before); practised on it (2026-12-04, tools/slurs.py practice, twice) 101 ms,
  // then the tree around it moved (the old table alone 89 -> 102 ms the same evening): to be practised again on
  // a settled tree. The English horn (its G3 at
  // the soft side -44 c, its F5 an octave down), the duduk, the shawm and the shehnai (loud reeds with
  // little range of their own; with it the shawm's G4, B4, D5 went flat at the loud side) kept 0.
  // (The oboes', by the owner's ear among the others: "reed bite dynamics" approved 2026-12-04, the oboe's own on the review's rounds.)
  // (As the defaults below stand, later rounds gave them their own: the oboes 0.85 and 1.6 with PJ_OBOE_DYN, the
  // English horn and duduk 1.0 and 2.0, the shawm and shehnai 1.0 and 3.0. The sentences above are the history.)
  {
    const std::string n = inst_.name;
    const bool sax = std::strcmp(inst_.family, "sax") == 0,
               full = sax || std::strcmp(inst_.family, "clarinet") == 0 || std::strcmp(inst_.family, "bassoon") == 0;
    const bool dbl = n == "english-horn" || n == "duduk", hard = n == "shawm" || n == "shehnai";
    // Oboe reed-driven dynamic brightness (PJ_OBOE_DYN=1, OrchestraReview Oboe/Bassoon #1): enables
    // gentle bite opening (0.85) and soft-lip damping (1.6) on oboe variants; at mezzo-forte (dyn=0.5)
    // both factors equal exactly 1.0 so practised mf slurs stay untouched; 0 restores 0/0.
    const bool oboeDyn = (n == "oboe" || n == "wiener-oboe" || n == "baroque-oboe") && knob("PJ_OBOE_DYN", 1) > 0;
    const bool bsn = std::strcmp(inst_.family, "bassoon") == 0;
    kDynOpen_ = knob("PJ_REEDDYNOPEN", bsn || dbl || hard ? 1.0 : oboeDyn ? 0.85 : full ? 1.5 : 0.0);
    kDynDamp_ = knob("PJ_REEDDYNDAMP", full || hard ? 3.0 : dbl ? 2.0 : oboeDyn ? 1.6 : 0.0);
  }
  // The saxophone's colour with the dynamics (PJ_SAX_COLOUR, 0.7 by default; 1 full, 0 off, as before 2026-12-06). The bite above
  // scales the reed's opening and the breath together, so the reed plays the same oscillation smaller: on a
  // conical bore the reed beats from its threshold on (an inverse bifurcation: the alto's E4 starts at
  // gamma 0.39 already shut 19 % of the cycle), the closed share and so the spectrum fixed by the cone's
  // missing apex (Dalmont, Gilbert & Kergomard 2000: the Helmholtz-motion analogy), and a breath ramp at one
  // opening moves the colour little (alto E4 gamma 0.39 -> 1.0: x1.45 in rms frequency; E3 none). What does
  // darken it is the lip's damping (the same ramp with the reed's damping x6: x0.55): the soft player's
  // more lower lip and less mouthpiece, the subtone. So, softer than mezzo-forte, the damping x e^(soft
  // (0.5 - dyn)) (PJ_SAXC_SOFT, 6), no further than leaves the reed's corner frequency (fr / qr) PJ_SAXC_CAP
  // (0.4) x fr / f0 times the note's (a high note damped as a low one dies: the subtone is the low register's),
  // and the breath raised with it as the damping raises the threshold (measured on the alto, E3..B4: the
  // threshold gamma ~ 1 + 0.2 qr; PJ_SAXC_COMP, 0.2), the support a subtone needs.
  {
    const bool sax = std::strcmp(inst_.family, "sax") == 0;
    const bool shn = std::strcmp(inst_.name, "shehnai") == 0 && knob("PJ_SHEHNAI_BRIGHT", 1) > 0;
    // (PJ_SAX_COLOUR is the amount, the soft damping's exponent x it: 0.5 since 2026-12-06, the owner liking both the
    // before and colour1 pairs, "perhaps something that would take 50 % of both"; then "0.7x color1 and 0.3x before": 0.7; 1 colour1, 0 as before)
    // (PJ_SHEHNAI_BRIGHT=1, OrchestraReview World: conical-bore shehnai soft-lip damping below mf so velocity moves
    // spectral centroid instead of acting like a fader; at mf (dyn=0.5) damping is unchanged; 0 restores prior.)
    const double amount = sax ? std::max(0.0, knob("PJ_SAX_COLOUR", 0.7)) : 0.0;
    const bool on = amount > 0;
    kColSoft_ = on ? amount * knob("PJ_SAXC_SOFT", 6) : shn ? knob("PJ_SHEHNAI_SOFT", 4.0) : 0;
    kColComp_ = on ? knob("PJ_SAXC_COMP", 0.2) : shn ? knob("PJ_SHEHNAI_COMP", 0.15) : 0;
  }
  // (The slurs, starts and intervals practised (src/slurs.h) are a table by name: an instrument of another's design and
  // calibration, calibName, may play with its. Until 2026-12-20 the Wiener and the Baroque oboe, the French
  // bassoon, the Oehler and the classical clarinet had none at all.
  // Measured (slurred pairs and starts over each compass, the notes over 20 c off, own -> borrowed): the Oehler
  // clarinet's starts 1 -> 0 of 90 and settled sooner, its slurs 2 -> 2 of 336: both; the French bassoon's slurs
  // 17 -> 10 of 276, its starts 4 -> 5 of 76: the slurs alone; the classical clarinet's the same either way, the
  // Wiener and the Baroque oboe worse (their B5 started an octave low): not. PJ_REED_KIN=0: none, 2: all five.)
  ways_ = startWays_ = inst_.name;
  const double kin = knob("PJ_REED_KIN", 1);
  const bool oehler = std::strcmp(inst_.name, "oehler-clarinet") == 0, french = std::strcmp(inst_.name, "french-bassoon") == 0;
  if (kin > 1 || (kin > 0 && (oehler || french))) ways_ = calibName(inst_.name);
  if (kin > 1 || (kin > 0 && oehler)) startWays_ = ways_;
  kVelDyn_ = knob("PJ_VELDYN", 0.35);
  kRollLip_ = knob("PJ_ROLLLIP", 0.5);  // pitch bend: lip force x e^(+-0.5)
  kP_ = knob("PJ_P", 1);
  air_ = knob("PJ_AIR", 0.35);
  wander_ = knob("PJ_WANDER", 1);
  // A reed player listens and tunes with the lips on every held note (the
  // reed's pitch moves with the breath and the attack far more than a
  // flute's); an ensemble's just intonation sets the target instead.
  ear_ = knob("PJ_REEDEAR", 1) > 0;
  kEarStart_ = knob("PJ_REEDEARSTART", inst_.design ? inst_.design->reed.earStart : 0);  // s on the note before the ear listens
  kRingT_ = knob("PJ_REEDSLURDOWNT", 0.008);   // s: the tongue on the reed in a slur down onto a subharmonic
  kEarRange_ = knob("PJ_REEDEARRANGE", 120);    // cents: a larger error is another regime
  // A bagpipe's chanter reed sits in the bag: no lips to tune or bend with,
  // the bag's pressure steady.
  bag_ = std::strcmp(inst_.family, "bagpipe") == 0;
  shehnai_ = std::strcmp(inst_.name, "shehnai") == 0;
  duduk_ = std::strcmp(inst_.name, "duduk") == 0;
  if (duduk_ && knob("PJ_DUDUK_EXPRESS", 1) > 0) vibRate_ = vibBase_ = 4.1;  // (a cue's rate multiplies it: Performer::direct)
  if (bag_) ear_ = false;
}

// How the clarinet, the oboe, the cor anglais are held into the room (src/heldaim.h): lifted with
// the playing, bowed into a phrase's end, the bell circling a little, wider over a long note.
void ReedPlayer::aim(double dt) {
  if (!aimKind_) {
    aimKind_ = true;
    seated_ = std::strcmp(inst_.family, "bassoon") == 0;
    heldAim_.setKind(seated_ ? HeldAim::kSeated : HeldAim::kFree, familySeed(12 * 256 + aimSeed_, Stream::kReedAim, aimSeed_));
  }
  if (aimNew_) {
    aimNew_ = false;
    heldAim_.newPhrase();
  }
  const bool on = note_ >= 0 && blowing_;
  const double loud = std::clamp(dyn_ + breathCtl_ + velDyn_, 0.0, 1.0);
  const double high = note_ >= 0 ? std::clamp((note_ - (inst_.hi + inst_.transpose - 12)) / 12.0, 0.0, 1.0) : 0.0;  // (over its top octave, sounding)
  const double accent = cued_ ? std::max(0.0, double(cue_.v[kCueAccent])) : 0.0;
  double down = 0, side = 0, turn = 0;
  if (seated_) {  // (aimSet_: m)
    double ahead = 0;
    heldAim_.stepSeated(dt, on, loud, high, accent, aimEnd_, sinceOn_, sinceOff_, &side, &ahead);
    if (std::fabs(ahead - aimSet_[0]) + std::fabs(side - aimSet_[1]) > 0.0005) {
      aimSet_[0] = ahead, aimSet_[1] = side;
      reed_.setSeated(side, ahead);
    }
    return;
  }
  heldAim_.step(dt, on, loud, high, accent, aimEnd_, sinceOn_, sinceOff_, &down, &side, &turn);
  if (std::fabs(down - aimSet_[0]) + std::fabs(side - aimSet_[1]) > 0.002) {
    aimSet_[0] = down;
    aimSet_[1] = side;
    reed_.setPose(down, side, turn);
  }
}

void ReedPlayer::windNow(WindFrame* f) const {
  WindPlayer::windNow(f);
  const Embouchure& e = reed_.embouchure();
  f->lung = float(e.lung);  // (the vibrato in it)
  f->tongue = float(e.tongue);
  f->air = airDrawn_;
  if (reed_.aimed()) f->moves = true, f->down = float(aimSet_[0]), f->side = float(aimSet_[1]);
  if (seated_ && f->moves && aimSet_[0] > -0.99)
    f->down = float(std::atan(aimSet_[0] / BassoonFold::kBell)), f->side = float(std::atan(aimSet_[1] / BassoonFold::kBell));
}

ReedPlayer::~ReedPlayer() {
  if (dropped_ > 1)
    std::fprintf(stderr, "%s seat %u: %d keys outside its sounding range ignored in all, MIDI %d .. %d, the last at %.2f s\n", inst_.name, aimSeed_, dropped_, dropLo_, dropHi_, dropAt_);
  if (tracing()) {
    strayEnd();
    if (strayNotes_ > 0) std::fprintf(stderr, "reed %s seat %u: %lld of %lld notes over 0.1 s in another regime\n", inst_.name, aimSeed_, strayNotes_, notes_);
  }
}

bool ReedPlayer::tracing() {
  static const bool k = knob("PJ_REED_TONGUE_TRACE", 0) > 0;
  return k;
}

std::string ReedPlayer::traceHead() const {
  char b[96];
  std::snprintf(b, sizeof b, "reed %s seat %u %.3f s n%lld %d", inst_.name, aimSeed_, now_, notes_, note_);
  return b;
}

// (the note over: told where it sounded past the ear's range, another regime, for over 0.1 s)
void ReedPlayer::strayEnd() {
  if (strayT_ > 0.1) {
    ++strayNotes_;
    std::fprintf(stderr, "%s v%d: %.2f s out of the ear's range, last heard %+.0f c off\n", traceHead().c_str(), keyVel_, strayT_, strayErr_);
  }
  strayT_ = strayErr_ = 0;
}

void ReedPlayer::seed(unsigned s) {
  aimSeed_ = s;
  rng_.reseed(streamSeed(Stream::kReedPlayer, s));
  scoopRng_.reseed(streamSeed(Stream::kReedScoop, s));
  kanRng_.reseed(streamSeed(Stream::kReedKan, s));
  vib_.seed(s);
  // heldAim_ is seeded lazily in aim() under a once-only guard; clearing it re-seeds heldAim_ with the new
  // aimSeed_ on the next aim(), so a re-seeded player matches a fresh one (lens review T5b13a5c3).
  aimKind_ = aimNew_ = aimEnd_ = false;
  aimSet_[0] = -1, aimSet_[1] = 0;
  if (s == 0) return;
  for (int i = 0; i < 4; ++i) urand();
  ownWays();
}

double ReedPlayer::scoopNow() const {
  if (scoopAmt_ == 0 || sinceScoop_ >= 0.015 + scoopRise_) return 0;
  if (sinceScoop_ < 0.015) return scoopAmt_;
  const double u = (sinceScoop_ - 0.015) / scoopRise_;
  return scoopAmt_ * (1 - u * u * (3 - 2 * u));
}

// (The double reeds' 50 down and 25 up are what the lips give a small reed: a file's wider bend stops there, as the
// player's would. The fingers' help is the clarinet's, below.)
void ReedPlayer::bendRange(double* pDown, double* pUp) const {
  double &down = *pDown, &up = *pUp;
  const char* f = inst_.family;
  down = 50, up = 25;
  if (std::strcmp(f, "sax") == 0) down = 100, up = 40;
  else if (std::strcmp(f, "clarinet") == 0) {
    // (PJ_CLAR_GLISS_BEND=1, OrchestraReview Flute/Clarinet #13: expand clarinet wheel bend
    // range up to +-PJ_CLAR_BEND_SEMI (default 2, up to 12 semitones for Rhapsody in Blue
    // finger-slide glissandi & klezmer sírás) while preserving lip-bend sensitivity for small
    // rolls; 0: legacy -60/+25 c.)
    static const bool kClarGliss = knob("PJ_CLAR_GLISS_BEND", 1) > 0;
    static const double kClarSemi = std::clamp(knob("PJ_CLAR_BEND_SEMI", 2.0), 0.6, 12.0);
    if (kClarGliss) {
      down = 100.0 * kClarSemi;
      up = 100.0 * kClarSemi;
    } else {
      down = 60;
      up = 25;
    }
  }
  else if (std::strcmp(f, "duduk") == 0) down = 150, up = 50;
  else if (shehnai_) down = 200, up = 120;  // (noteOn's meend tables, kUpTo and kDownTo, were measured with these)
}

double ReedPlayer::bendNow() const {
  static const bool kOn = knob("PJ_REEDBEND", 1) > 0;
  const double roll = roll_ + scoopNow();
  if (!kOn || bag_ || roll == 0) return scoopNow() * 100;
  double down, up;
  bendRange(&down, &up);
  return roll * (roll < 0 ? down : up);
}

double ReedPlayer::knownCents(bool ear) const {
  const double lo = dynLo[note_], hi = std::max(lo, dynHi[note_]);
  const double u = hi > lo ? std::clamp((playedDyn_ - lo) / (hi - lo), 0.0, 1.0) * (Calibration::kOffs - 1) : 0;
  const int k = std::min(int(u), Calibration::kOffs - 2);
  const double e = startOff[note_][k] + (u - k) * (startOff[note_][k + 1] - startOff[note_][k]);
  const double s = earSlope[note_][k] + (u - k) * (earSlope[note_][k + 1] - earSlope[note_][k]);
  return e + (ear ? earCorr_ * s : 0);
}

double ReedPlayer::pitchTrim() const {
  static const double kOn = std::min(knob("PJ_REED_LENGTH", 1), 4.0);
  if (note_ < 0 || bag_ || kOn <= 0) return 0;
  // (from what is known of the note to what is heard of it, slower than a vibrato: 0.15 s)
  const double known = knownCents(ear_);
  return kOn * std::clamp((ear_ ? earCents_ : 0) - (known + trimHeard_), -45.0, 45.0);
}

void ReedPlayer::setHold(bool h) {
  hold_ = h;
  // (a fall or a sob under way releases its note when it ends, once: the pedal let go mid-fall must not
  // release it early and then a second time at the fall's end, which would take the next note's
  // articulation from the fall's end and arm a tongue-stop on a silent note, lens review T9b3385bb)
  if (!h && stackTop_ == 0 && blowing_ && fallLeft_ <= 0 && sobLeft_ <= 0) {
    blowing_ = false;
    sinceOff_ = 0;
    released();
  }
}

void ReedPlayer::noteOn(int midi, int velocity) {
  // A bagpipe's low keys: its drones, each pipe tuned to its key (and
  // sounding as long as it is held, from the bag).
  if (bag_ && inst_.droneLo >= 0 && midi < inst_.lo + inst_.transpose && midi >= inst_.droneLo + inst_.transpose) {
    Drone* d = nullptr;
    for (Drone& x : drones_)
      if (x.midi == midi) d = &x;
    for (Drone& x : drones_)
      if (!d && !x.pipe.sounding()) d = &x;
    if (!d) { d = &drones_[droneNext_]; droneNext_ = (droneNext_ + 1) % 4; }
    d->midi = midi;
    const uint32_t slot = uint32_t(d - drones_);
    // (each pipe's noise by the player too, the seat Ensemble gives: two pipers' drones are not one stream)
    // (the pipes' A, one parse with the chanter's geometry, src/reed.cc's bagpipePitchHz: the two never
    // disagree and an invalid value is said once, lens review T03500ece)
    static const double kBagRatio = bagpipePitchHz() / 440.0;
    const double hz = tunedHz(midi) * kBagRatio * (1 + 0.0015 * urand());
    d->pipe.start(fs_, hz, streamSeed(Stream::kBagpipeDrone, aimSeed_, uint32_t(midi), slot));
    // A Highland pipe's three drones are two tenors and a bass: a drone within an octave of the chanter's low A is a
    // tenor, and its twin starts with it. The piper tunes the tenors to each other until the beat all but stops: the
    // twin within +-0.35 c of the first (a beat of a tenth of a hertz at A3 at most), its own reed noise
    // (PJ_BAGPIPE_TENORS 2; 1: one pipe a key, as before 2026-12-13).
    static const bool kTenors = knob("PJ_BAGPIPE_TENORS", 2) >= 2;
    d->twin.stop();
    if (kTenors && midi >= inst_.lo + inst_.transpose + 2 - 12)
      d->twin.start(fs_, hz * (1 + 0.0002 * urand()), streamSeed(Stream::kBagpipeTenor, aimSeed_, uint32_t(midi), slot));
    // (the chanter let go before: its note is over. Left in note_ it was blown again with the drones, and went on after them)
    if (!blowing_) note_ = -1;
    blowing_ = true;
    (void)velocity;
    return;
  }
  if (!info(midi)) {
    // (a key outside the written range is no note: said once per voice, not for every key of a file, so
    // "out of range" is distinguishable from "the model failed to speak", lens review T7fbffa59)
    dropLo_ = std::min(dropLo_, midi), dropHi_ = std::max(dropHi_, midi);
    dropAt_ = now_;
    if (tracing() && dropped_ > 0) std::fprintf(stderr, "reed %s seat %u %.3f s: key %d outside its range, ignored\n", inst_.name, aimSeed_, now_, midi);
    if (++dropped_ == 10 || dropped_ == 100 || dropped_ == 1000)
      std::fprintf(stderr, "%s seat %u: %d keys outside its sounding range by %.2f s\n", inst_.name, aimSeed_, dropped_, now_);
    if (dropped_ == 1) {
      std::fprintf(stderr, "%s seat %u, %.2f s: key %d outside its sounding range (MIDI %d .. %d", inst_.name, aimSeed_, now_, midi,
                   inst_.lo + inst_.transpose, inst_.hi + inst_.transpose);
      if (inst_.droneLo >= 0) std::fprintf(stderr, ", the drones from %d", inst_.droneLo);
      std::fprintf(stderr, "): ignored; any more are counted\n");
    }
    return;
  }
  sobLeft_ = 0;
  if (tracing()) strayEnd();
  ++notes_;
  askedVel_ = velocity;
  pressKey(midi);
  const bool legato = note_ >= 0 && blowing_ && (stackTop_ > 1 || hold_);
  // (held into the room: a new phrase after a rest or a phrase's end; src/heldaim.h)
  if (!legato && (sinceOff_ > 0.35 || aimEnd_)) aimNew_ = true;
  aimEnd_ = cued_ && cue_.v[kCuePhraseEnd] > 0.5f;
  Articulation art = articulate(midi, velocity, legato);
  // (the director's joins, src/joins.h: 1 slurred, 2 the tongue brushing the air that goes on, 3 tongued)
  if (cued_ && !bag_ && legato && art != kArtGlide) {
    const int join = int(std::lround(cue_.v[kCueJoin]));
    if (join == 2 && art == kArtSlur) art = kArtTongueLegato;
    else if (join == 3 && (art == kArtSlur || art == kArtTongueLegato)) art = kArtTu;
  }
  // (a double-tongued run's back syllable, "ku" / "gu": the director's groups, the back of a pair or a three's last; applyNote)
  backNote_ = false;
  if (cued_ && !bag_ && (legato || sinceOff_ < 0.1) && art != kArtGlide && art != kArtSlur) {
    const int grp = int(std::lround(cue_.v[kCueTongue]));
    backNote_ = grp == 2 || grp == 5;
  }
  const int from = note_;
  toneFrom_ = from;
  toneGap_ = blowing_ ? 0.0 : sinceOff_;
  note_ = midi;
  glissFing_ = midi;
  fallLeft_ = 0;
  fallStep_ = 0;
  wheelStep_ = 0;
  wheelAt_ = -1;
  wheelInto_ = std::fabs(roll_) > 0.25;
  // Percussive reed slap tongue (PJ_REED_SLAP_TONGUE, OrchestraReview Flute/Clarinet #13):
  // auto (default) triggers on short loud jazz/pop attacks on bass clarinet, baritone or tenor sax
  // (velocity 115+, note under 160 ms); 1 on any detached note at velocity 110+; 2 on every detached
  // single-reed note (-seq test); 0 off. (The triggers are velocity and length, no accent cue; the
  // comment said "accented" and "staccato accent", lens review T80fa3e3a.)
  if (!legato && !bag_ && (std::strcmp(inst_.family, "clarinet") == 0 || std::strcmp(inst_.family, "sax") == 0)) {
    static const int kSlap = [] {
      const char* s = std::getenv("PJ_REED_SLAP_TONGUE");
      if (!s || !*s || std::strcmp(s, "auto") == 0) return -1;
      if (offWord(s)) return 0;
      if (s[1] == 0 && s[0] >= '1' && s[0] <= '2') return s[0] - '0';
      std::fprintf(stderr, "PJ_REED_SLAP_TONGUE=%s not understood (auto, off, 1, 2): auto used\n", s);
      return -1;
    }();
    const bool bigReed = std::strcmp(inst_.name, "bass-clarinet") == 0 ||
                         std::strcmp(inst_.name, "baritone-sax") == 0 ||
                         std::strcmp(inst_.name, "tenor-sax") == 0;
    const bool shortAccent = velocity >= 115 && cued_ && cue_.v[kCueOwnLen] > 0 && cue_.v[kCueOwnLen] < 0.16f;
    const bool fire = kSlap == 2 || (kSlap == 1 && velocity >= 110) ||
                      (kSlap < 0 && bigReed && (jazzPiece() || popPiece()) && shortAccent);
    if (fire) reed_.slapPulse(3.5e-4 * (velocity / 127.0), 0.003);
    if (fire && tracing()) std::fprintf(stderr, "%s v%d: slap tongue\n", traceHead().c_str(), velocity);
  }
  // A jazz saxophonist's scoop (PJ_SAX_SCOOP, 1; 0: none, as before 2026-12-03): a tongued note
  // that starts under its pitch, the jaw dropped, and rises into it. Chosen by rule, as a player
  // does: seldom on its own (0.1), more on an accent (+0.25, the director's), at a phrase's start
  // (+0.15) and after a leap up of a third or more (+0.2), at most one in two; a soft key half as
  // often. 40-80 c under (the lips' roll and the ear's aim), held 15 ms, in by 60-110 ms.
  scoopAmt_ = 0;
  sinceScoop_ = 0;
  {
    static const bool kScoop = knob("PJ_SAX_SCOOP", 1) > 0;
    if (kScoop && !legato && !bag_ && jazzPiece() && std::strcmp(inst_.family, "sax") == 0) {
      const double accent = cued_ ? std::max(0.0, double(cue_.v[kCueAccent])) : 0.0;
      double p = 0.1 + 0.25 * std::min(1.0, accent) + (sinceOff_ > 0.35 ? 0.15 : 0.0) + (from >= 0 && midi - from >= 4 ? 0.2 : 0.0);
      p = std::min(p, 0.5) * (velocity < 50 ? 0.5 : 1.0);
      const double u = scoopRng_.unit(), depth = scoopRng_.unit(), rise = scoopRng_.unit();
      if (u < p) {
        scoopAmt_ = -(0.4 + 0.4 * depth);
        scoopRise_ = 0.06 + 0.05 * rise;
        if (tracing()) std::fprintf(stderr, "%s v%d: scoop %.0f c, in by %.3f s\n", traceHead().c_str(), velocity, bendNow(), 0.015 + scoopRise_);
      }
    }
    // Shehnai vocalic meend glide (PJ_SHEHNAI_IDIOM=1, OrchestraReview World):
    // on slurred or close stepwise/3rd-5th intervals, glide smoothly from the previous pitch into the target.
    static const bool kShehnai = knob("PJ_SHEHNAI_IDIOM", 1) > 0;
    if (shehnai_ && kShehnai && from >= 0 && from != midi && std::abs(midi - from) <= 5 &&
        (legato || sinceOff_ < 0.22)) {
      // (PJ_SHEHNAI_MEEND, 1: the glide starts on the previous note's pitch, at most 400 c away: the interval's
      // cents over what bendRange gives a unit of roll here, 200 c down and 120 c up. 0, as until 2026-12-18: 0.7 of
      // the interval in units of roll, which began a step up 40 c under the note left (-140 c for a semitone, -280 for
      // a tone, -400 for a minor third) and a step down short of it (84 c for a semitone, 180 at most).)
      static const bool kFromPitch = knob("PJ_SHEHNAI_MEEND", 1) > 0;
      // (And no deeper than the note glided into holds its register under, PJ_SHEHNAI_MEEND_HOLD, 1: measured over
      // every tongued pair within 5 semitones, C4 .. G5, at velocity 90 after a 70 ms gap, the second note's pitch
      // half a second in. Without the glide 2 of 170 pairs were off by 50 c; with the old one 29, with this one from
      // the previous pitch 24, nearly all an octave off for the whole note: a glide up into D5, F#5 or G5 held the
      // low register, one down into E4, F4 or D#5 overblew. The depths below are the deepest of 400, 200, 100, 50
      // and 0 c at which no pair into that note failed; then, from the same pairs at velocities 60 and 115, none up
      // into E5 or F5 (soft, they held the low register) and none down into G#4, D5 or E5 (loud, they overblew).
      // 0: 400 c everywhere, as measured first.)
      static const bool kHold = knob("PJ_SHEHNAI_MEEND_HOLD", 1) > 0;
      //                                   C4   C#4  D4   D#4  E4   F4   F#4  G4   G#4  A4   A#4  B4   C5   C#5  D5   D#5  E5   F5   F#5  G5
      static const int kUpTo[20] = {400, 400, 400, 400, 400, 400, 400, 400, 400, 400, 400, 400, 400, 400, 50, 0, 0, 0, 0, 0};
      static const int kDownTo[20] = {400, 400, 400, 400, 50, 0, 50, 400, 0, 400, 400, 400, 400, 400, 0, 0, 0, 400, 400, 400};
      const bool inTable = kHold && midi >= 60 && midi <= 79;
      // (Slurred, the glide sounds since 2026-12-20, its clock its own: before it ran on the last tongued note's, over
      // before the slur came. The same scan slurred, tools/meendscan.py SLUR=1: into C#4 from above and D5 from below
      // the note changed register; none there.)
      const bool slurNo = kHold && legato && ((midi == 61 && from > midi) || (midi == 74 && from < midi));
      const double cents = slurNo ? 0 : std::clamp(100.0 * (from - midi), -double(inTable ? kUpTo[midi - 60] : 400), double(inTable ? kDownTo[midi - 60] : 400));
      double down, up;
      bendRange(&down, &up);
      const double st = kFromPitch ? (cents < 0 ? cents / down : cents / up) : std::clamp(0.7 * (from - midi), -2.0, 1.5);
      scoopAmt_ = st;
      scoopRise_ = 0.085 + 0.035 * scoopRng_.unit();
      if (tracing()) std::fprintf(stderr, "%s v%d: meend from %d, %.0f c, in by %.3f s\n", traceHead().c_str(), velocity, from, bendNow(), 0.015 + scoopRise_);
    }
  }
  // A key harder (or softer) than the note can be played: the dynamics stop
  // at the note's calibrated range, and the attack with them (the tongue, the
  // accent, the fingers as for the dynamics it gets). A reed has more states
  // than the note, and the attack decides which it falls into: a forte attack
  // on a mezzo-forte breath is not a way the calibration has played the note
  // (the English horn's G#3 spoke an octave up from any key over 64).
  voiceOver_ = 0;
  static const bool kDynFree = knob("PJ_DYNFREE", 0) > 0;  // (as render()'s: the key past the range too)
  if (!bag_ && !kDynFree && art != kArtGlide && kVelDyn_ > 0) {
    const double want = dyn_ + breathCtl_ + kVelDyn_ * (velocity - 64) / 63.0;
    const double got = std::clamp(want, voicedLo(midi), std::max(voicedLo(midi), dynHi[midi]));
    const int asked = velocity;
    const int v = int(std::lround(velocity - 63 * (want - got) / kVelDyn_));
    velocity = want > got ? std::clamp(v, std::min(velocity, 64), velocity)
                          : std::clamp(v, velocity, std::max(velocity, 64));
    // (a voiced note's: what the key lost here, given as level, PJ_REED_VOICEGAIN below; what is left over the range,
    // the breath's own, render() counts itself: until 2026-12-22 it was counted twice)
    voiceOver_ = std::clamp(want, 0.0, 1.0) - std::clamp(want - kVelDyn_ * (asked - velocity) / 63.0, 0.0, 1.0);
  }
  keyVel_ = velocity;
  // (... and a breath attack is a soft key's: a key brought up to the note's softest dynamics
  // is tongued, as the calibration played it there. The alto saxophone's E3, playable at
  // mezzo-forte only, spoke an octave up from a key of 30: a breath attack at that breath.)
  const bool breath = art == kArtBreath && (bag_ || velocity < breathBelow());
  Attack a = art == kArtSlur || art == kArtGlide ? kSlur
             : art == kArtTongueLegato || art == kArtDu ? kDu
             : breath ? kBreath
             : art == kArtAccent ? kAccent : kTu;
  // (A glide's soft key is its sign, not a diminuendo.)
  if (art != kArtGlide) velDynTarget_ = kVelDyn_ * (velocity - 64) / 63.0;
  armBody(art != kArtGlide ? std::exchange(nextBody_, 0) : (nextBody_ = 0));
  a = slurPlan(from, a, art == kArtSlur);
  // (a double reed's "du" in a line, PJ_REED_DU: the embouchure as the slur practised between the two notes, the tongue
  // only touching the reed: duShape)
  // (and a "tu" there, PJ_REED_LINE_TU: the same embouchure, the tongue stopping the reed for its own time)
  static const bool kLineTu = knob("PJ_REED_LINE_TU", 1) > 0;
  duSlur_ = duStill_ = false;
  if ((a == kDu || (kLineTu && (a == kTu || a == kAccent))) && !ringing_ && legato && from >= 0 && from != note_ && duOn()) {
    if (slurGesture(ways_, from, note_, std::clamp(dyn_ + breathCtl_ + velDynTarget_, 0.0, 1.0), &gesture_, sinceOn_) && !gesture_.fails)
      duSlur_ = practised_ = true;
    else
      duStill_ = a == kDu;  // (a step nobody found a way to slur: duShape)
  }
  if (a != kSlur) velDyn_ = velDynTarget_;
  const double over = std::max(0.0, (velocity - 50) / 77.0);
  velAccent_ = a == kAccent ? 1.2 * over : a == kTu ? 0.5 * over : 0;
  if (bag_) {
    // The bag: the same pressure whatever the key; the piper never tongues. A
    // note struck again (or tongued) is split from the last by Highland gracing:
    // throw on D, birl on low A, doublings on B/C#/E/F#, grip, or single high-G/E gracenote.
    velDynTarget_ = velDyn_ = velAccent_ = 0;
    bodyIn_ = -1, course_ = BodyCourse{};  // (no body of its own: the bag's)
    // (The bag keeps the reed going between keys: a key soon after a release is
    // split by a grace note, not started again.)
    if (a != kSlur && a != kBreath && (blowing_ || sinceOff_ < 0.08)) {
      static const bool kGracing = knob("PJ_BAGPIPE_GRACING", 1) > 0;
      graceN_ = graceIdx_ = 0;
      auto pushGrace = [&](int written, double dur) {
        const int g = written + inst_.transpose;
        if (graceN_ < 4 && info(g)) {
          graceSeq_[graceN_] = g;
          graceDur_[graceN_] = dur;
          ++graceN_;
        }
      };
      const int wTo = note_ - inst_.transpose;
      const int wFrom = from >= 0 ? from - inst_.transpose : -1;
      const bool accented = a == kAccent || (cued_ && cue_.v[kCueAccent] >= 0.4f);
      if (kGracing && wTo == 74 && wFrom >= 67 && wFrom <= 73) {
        // Throw on D: low G -> D -> C# -> D.
        pushGrace(67, 0.024); pushGrace(74, 0.020); pushGrace(73, 0.024);
      } else if (kGracing && wTo == 69 && (wFrom == 69 || (wFrom == 71 && accented))) {
        // Birl on low A: low G -> A -> low G -> A.
        pushGrace(67, 0.022); pushGrace(69, 0.020); pushGrace(67, 0.022);
      } else if (kGracing && (wTo == 71 || wTo == 73 || wTo == 76 || wTo == 78) && (wTo == wFrom || accented)) {
        // Highland doubling: high G -> note -> secondary cut (D5 on B/C#, F#5 on E, G5 on F#) -> note.
        const int cut2 = wTo <= 73 ? 74 : wTo == 76 ? 78 : 79;
        pushGrace(79, 0.024); pushGrace(wTo, 0.020); pushGrace(cut2, 0.024);
      } else if (kGracing && wFrom >= 67 && wFrom <= 73 && (wTo == 76 || wTo == 78) && !accented && scoopRng_.unit() < 0.35) {
        // Grip into E/F#: low G -> D -> low G -> note.
        pushGrace(67, 0.022); pushGrace(74, 0.020); pushGrace(67, 0.022);
      } else {
        // Single gracenote: high G (79), or E (76) on high G and high A; with PJ_BAGPIPE_GRACING=0 too, which leaves out
        // only the groups above (OrchestraReviewFixes.md).
        pushGrace(wTo < 79 ? 79 : 76, 0.030);
      }
      if (graceN_ > 0) {
        reed_.setHoles(info(graceSeq_[0])->holes, 2);
        graceLeft_ = graceDur_[0];
      }
      if (tracing()) {
        std::string line = traceHead() + ": graced from " + std::to_string(from) + " by";
        for (int i = 0; i < graceN_; ++i) {
          char b[32];
          std::snprintf(b, sizeof b, " %d/%.3f", graceSeq_[i], graceDur_[i]);
          line += b;
        }
        std::fprintf(stderr, "%s\n", line.c_str());
      }
      blowing_ = true;
      return;
    }
    graceN_ = graceIdx_ = 0;
    graceLeft_ = 0;
    applyNote(a == kSlur ? kSlur : kBreath);
    return;
  }
  graceN_ = graceIdx_ = 0;
  graceLeft_ = 0;
  applyNote(a);
  // Shehnai kan touch grace note on phrase starts / accents (PJ_SHEHNAI_IDIOM=1): brief 28 ms upper/lower touch.
  static const bool kShehnai = knob("PJ_SHEHNAI_IDIOM", 1) > 0;
  if (shehnai_ && kShehnai && !legato && (sinceOff_ > 0.25 || a == kAccent) && kanRng_.unit() < 0.4) {
    const int step = kanRng_.unit() < 0.7 ? 2 : -2;
    const int gk = note_ + step;
    if (info(gk)) {
      graceSeq_[0] = gk;
      graceDur_[0] = 0.028;
      graceN_ = 1;
      graceIdx_ = 0;
      graceLeft_ = 0.028;
      reed_.setHoles(info(gk)->holes, 2.5);
      if (tracing()) std::fprintf(stderr, "%s: kan on %d, %.3f s\n", traceHead().c_str(), gk, graceLeft_);
    }
  }
}

void ReedPlayer::noteOff(int midi) {
  if (midi < 0 || midi > 127) return;
  for (Drone& d : drones_)
    if (d.midi == midi) { d.pipe.stop(); d.twin.stop(); d.midi = -1; return; }
  liftKey(midi);
  if (midi != note_) return;
  if (stackTop_ > 0) {
    const int from = note_;
    cancelGlide();  // (a glide or scoop into the key let go is not the one's returned to)
    scoopAmt_ = 0;
    if (tracing()) strayEnd();  // (while note_ is the one that strayed)
    note_ = stack_[stackTop_ - 1];
    glissFing_ = note_;  // (or render() took the fingers home a second time, at a wheel's slow 0.35)
    // (a transition of its own: what the last key's noteOn left of its own is not this one's, nor its grace notes.
    // Planned at the velocity it is left with, the soprano's loud octave's touch by it: until 2026-12-20 at 64.)
    duSlur_ = duStill_ = backNote_ = false;
    toneFrom_ = -1;
    graceN_ = graceIdx_ = 0;
    graceLeft_ = 0;
    ++notes_;
    const Attack back = slurPlan(from, kSlur, true);
    keyVel_ = 64;
    applyNote(back);
  } else if (!hold_) {
    // Jazz/blues saxophone phrase-end fall (PJ_SAX_FALL=1, OrchestraReview Saxophones #4; 2 forces
    // on held accented notes in -seq): smoothly drops pitch ~3-4 semitones over 120 ms on release.
    static const double kFall = knob("PJ_SAX_FALL", 1.0);
    const bool isSax = std::strcmp(inst_.family, "sax") == 0;
    const bool wantFall = isSax && kFall > 0 && wheelAt_ < 0 && sinceOn_ >= 0.25 && keyVel_ >= 70 && note_ >= inst_.lo + inst_.transpose + 4 &&
                          (kFall >= 2.0 || ((jazzPiece() || popPiece() || ampedPiece()) && cued_ && cue_.v[kCuePhraseEnd] > 0.5f));
    // Armenian duduk expressive falling sob on phrase-end releases (PJ_DUDUK_EXPRESS=1,
    // OrchestraReview World p.2518; 2 forces in -seq, 0 off).
    static const double kDudukExp = knob("PJ_DUDUK_EXPRESS", 1.0);
    const bool wantSob = duduk_ && kDudukExp > 0 && sinceOn_ >= 0.38 &&
                         (kDudukExp >= 2.0 || (cued_ && cue_.v[kCuePhraseEnd] > 0.5f));
    if (wantFall) {
      fallLeft_ = fallDur_ = 0.12;
      fallStep_ = 0;
    } else if (wantSob) {
      sobLeft_ = sobDur_ = 0.085;
    } else {
      blowing_ = false;
      sinceOff_ = 0;
      released();
    }
  }
}

// A slur down an octave, a twelfth or two octaves: the note left is a harmonic of the new one
// and its air column goes on ringing in the new fingering, which holds it as its own second or
// third register (the oboe's C5 slurred to C4 stayed on C5; the bassoon's, the saxophones' low
// notes likewise). A player touches the reed with the tongue there, or the slur fails for him
// too. PJ_REEDSLURDOWN=0: a plain slur.
bool ReedPlayer::rings(int from, int to) const {
  static const bool kOn = knob("PJ_REEDSLURDOWN", 1) > 0;
  const int d = from - to;
  return kOn && from >= 0 && (d == 12 || d == 19 || d == 24);
}

// A leap down out of the clarinet's upper register into its chalumeau, wider than an octave (the widest
// interval its slurs are practised over): the column, still ringing at the note left, finds an upper
// resonance of the low fingering (its twelfth, its fifth harmonic) and the reed starts on that, not on the
// note. Measured 2026-12-11 (-play, v80, the joins tonguing them): 36 of 137 leaps down from B4..A#5 onto
// D3..A#4 sounded their twelfth for the whole note (C5 -> E3 a B4 at H3 +63 dB over H1), every one from
// 15 semitones on; slurred, -seq, the same. A clarinettist's tongue stays on the reed until the column is
// still: s of tongue, less the gap since the note left was released (PJ_CLAR_LEAPTONGUE, 0: as before).
// The bassoon's slurs into its tenor notes from A4 (their fingerings' sixth resonance, the half-hole with the flick
// vent): the column ringing at the note left finds a neighbouring resonance of the new fingering instead (D4 -> A4
// slurred at v40..v90 a D5, +456 c; F#4 -> A4 at v40 -1443 c; 7 of 13 notes from D3..G#4 slurred into A4 wrong at
// some of v40/80/110; A4 -> B4 at v20/v40 +856 c; in -play phrases B4 -> A4 +452..+649 c, 2026-12-12). The tongue
// on the reed for 20 ms less the gap, as the clarinet's leap down (PJ_BSN_LEAPTONGUE, s; 0: none): those 13 in tune,
// and four -play phrases over D4..B4 (legato and detached, v40 and v90) 25 of 280 notes off by 50 c, 31 with the
// slurs down left alone (the base: all 280 an octave low, the part folded). A semitone up (G#4 -> A4, A4 -> A#4)
// slurs by itself.
// A voiced note's softest breath (rp.voiceFrom): no lower than PJ_REED_VOICEFLOOR (0.35) of the dynamics, what is asked
// under it given as level (PJ_REED_VOICEGAIN). Down to the calibration's softest the oboe's voiced D#6 sounded 25-50 c
// flat in a played line (14 of 249 notes, tongued softly after a rest); from 0.35, none. 0: the calibration's.
// The clarinet's altissimo from 0.6 (PJ_CLAR_VOICEFLOOR): its calibration caps a note's softest at 0.5, and the
// written F6 learned there sat on the edge of its state, a slur into it at v40 drifting to the chalumeau over
// 0.2 s (2 of 28 ways; at 0.6 none).
double ReedPlayer::voicedLo(int m) const {
  static const double kFloorAll = knob("PJ_REED_VOICEFLOOR", 0.35), kFloorClar = knob("PJ_CLAR_VOICEFLOOR", 0.6);
  static const bool kOboeTop = knob("PJ_OBOE_TOP_GUARD", 1) > 0;
  const auto& rp = inst_.design->reed;
  const double kFloor = kFloorAll <= 0 ? kFloorAll : rp.voiceFloor > 0 ? rp.voiceFloor : std::strcmp(inst_.family, "clarinet") == 0 ? kFloorClar : kFloorAll;
  double lo = dynLo[m];
  if (kFloor > 0 && voicedNote(m)) lo = std::max(lo, kFloor);
  if (kOboeTop && std::strcmp(inst_.family, "oboe") == 0 && m >= 89) lo = std::max(lo, 0.45);
  return std::min(lo, std::max(dynLo[m], dynHi[m]));
}

double ReedPlayer::leapRing(int from, int to, double gap) const {
  if (from < 0 || to < 0) return 0;
  if (std::strcmp(inst_.family, "bassoon") == 0) {
    static const double kB = knob("PJ_BSN_LEAPTONGUE", 0.02);
    const NoteInfo *a = info(from), *b = info(to);
    const bool highBsn = (b && b->harmonic >= 4);
    if (kB <= 0 || !a || !b || !highBsn || to == from || to - from == 1) return 0;
    return std::max(0.0, kB - gap);
  }
  static const double kT = knob("PJ_CLAR_LEAPTONGUE", 0.04);
  if (kT <= 0 || from <= to || std::strcmp(inst_.family, "clarinet") != 0) return 0;
  const NoteInfo *a = info(from), *b = info(to);
  if (!a || !b || a->harmonic <= b->harmonic) return 0;
  // (Out of the altissimo, its third resonance, the same at any step down: slurred from written C#6 to C6 the
  // column stayed between the two, -184 c, for the whole note.)
  if (from - to <= 12 && a->harmonic < 3) return 0;
  // (Tongued again after a rest, the gap does not shorten it below the keys' travel (PJ_CLAR_LEAPKEYS, s; 0: as
  // before 2026-12-13): the fingers move when the note comes, not in the rest, and the tongue that left the reed
  // at once set the column going on a fingering still on its way down from the altissimo. The clarion's A5 and
  // Bb5 re-tongued 0.06-0.4 s after a note of the altissimo sounded their twelfth below in 40 of 756 (-play, dry,
  // v40, v64, v100), with it in none; 5 ms as without, 10 ms and over none: a key's spring takes 16 ms.)
  static const double kKeys = knob("PJ_CLAR_LEAPKEYS", 0.02);
  return std::max(gap > 0 ? kKeys : 0.0, kT - gap);
}

// The skilled start's ring of the column (ReedParams::prime), the design's; and the clarinet's on the notes of
// its clarion, the register key's (PJ_CLAR_PRIME, m^3/s, as the English horn's; 0: none, as before 2026-12-11).
// There the first mode of the long fingering is a twelfth under the note, the register vent too small to kill it
// at the top: a tongued start found it first. Measured 2026-12-11 (-play, dry, isolated notes at v40/80/115): A5
// (written B5) sounded D4 for 350-395 ms of a 0.5 s note, F5..A#5 20-65 ms; with this start none, at 3e-5 A5 v40
// still all D4. The clarion's 90 % level from 85-165 ms to 10-60 ms at v40..v80.
// (A voiced top note of a saxophone, ReedParams::voiceFrom, is not rung by the second register's start: the mouth
// tuned to it does that work. Rung (PJ_SAX_PRIME_SOP), the soprano's D#6 fell an octave from a soft tongued start in
// 4 of 28 ways, unrung 1 (a slur down a fifth out of it, as without the ring). The clarinet's altissimo keeps its
// ring: unrung its written F6 fell in 20 of 28. PJ_REED_VOICEPRIME=1: rung as the register's other notes.)
bool ReedPlayer::voicedNote(int note) const {
  const auto& rp = inst_.design->reed;
  return rp.voiceFrom > 0 && note - inst_.transpose >= rp.voiceFrom;
}

double ReedPlayer::primeOf(int note) const {
  const double own = inst_.design->reed.prime;
  // (the saxophones' second register the same way, from the octave key's vent (PJ_SAX_PRIME, m^3/s, the alto's and the
  // tenor's; the soprano's PJ_SAX_PRIME_SOP, the baritone's PJ_SAX_PRIME_BARI; all three 0: none, as before 2026-12-13): tongued, its notes began in the first register, an octave low for 20-75 ms (tools/attacks.py's
  // starts read from the first 0.4 s: the alto's F5 and G5, the soprano's Bb5..C6 at every velocity, the tenor's B4
  // and C#5). With it the alto's second register's tongued starts 24 -> 1 of 90 wrong for 20 ms or more, the tenor's
  // 19 -> 0 of 84, the baritone's 21 -> 14 of 84. Not while the calibration learns the notes (PJ_SAX_PRIME_CAL, 0): it
  // learns them from the plain start, as slurs reach them; learned with it, the tenor's C5 moved to other lips and
  // 7 of 27 slurs into it settled an octave low (1 before); the soprano's B5 learned lips (x2.20, breath x1.45) that
  // held its octave below at 5 of 11 starts. The soprano's own, PJ_SAX_PRIME_SOP: its Bb5 at every velocity (35 ms an
  // octave low) and B5 now speak at once, its starts 48 -> 26 of 306 wrong for 20 ms or more; C6 still 35 ms low)
  if (own == 0 && note >= 0 && std::strcmp(inst_.family, "sax") == 0) {
    static const double kSax = knob("PJ_SAX_PRIME", 1e-4), kSop = knob("PJ_SAX_PRIME_SOP", 1e-4);
    static const double kBariLow = knob("PJ_BARISAX_LOW", 1.0);
    static const bool kCal = knob("PJ_SAX_PRIME_CAL", 0) > 0;
    if (learningBare() && !kCal) return 0;
    static const bool kRing = knob("PJ_REED_VOICEPRIME", 0) > 0;
    if (!kRing && voicedNote(note)) return 0;
    const NoteInfo* i = info(note);
    // (PJ_BARISAX_LOW=1, OrchestraReview Saxophones #3: baritone sax low register C#2..G2 (MIDI 37..43)
    // gets a gentle fundamental bore prime at tongue release so the 2.2 m cone locks immediately onto
    // H1 (< 120 ms speech, H2 < H1 + 6 dB) instead of jumping to its octave; 0 restores prior.)
    if (kBariLow > 0 && std::strcmp(inst_.name, "baritone-sax") == 0 && note <= 43 && i && i->harmonic == 1)
      return kBariLow * 1.2e-4;
    // (the baritone's own, PJ_SAX_PRIME_BARI (5e-4; 1e-4: as before 2026-12-19): its bore is twice the alto's in
    // every length, so the same ring takes about four times the flow. At 1e-4 its sounding E4 and F#4 (written C#6,
    // D#6) began in another register for 50-260 ms at every velocity; over its sounding E4's neighbours C4..A4, six
    // velocities, 19 of 60 starts wrong for 20 ms or more, now 8, 1960 ms in all -> 330, the attack's overshoot over
    // the held level +0.5 -> +0.8 dB (8e-4: 5 and 250 ms, +1.2 dB). Lens review T26487913.)
    static const double kBari = knob("PJ_SAX_PRIME_BARI", 5e-4);
    if (!(i && i->harmonic >= 2)) return 0;
    return std::strcmp(inst_.name, "soprano-sax") == 0 ? kSop : std::strcmp(inst_.name, "baritone-sax") == 0 ? kBari : kSax;
  }
  if (own == 0 && note >= 0 && std::strcmp(inst_.family, "oboe") == 0) {
    // Oboe skilled start (PJ_OBOE_PRIME, default 8e-5 m^3/s, OrchestraReview Oboe/Bassoon #2):
    // rings the bore at the note's pitch on tongued attacks (as bassoon & English horn already do)
    // to eliminate flat-then-snap attacks on oboe/wiener-oboe/baroque-oboe; 0 restores prior.
    static const double kOboe = knob("PJ_OBOE_PRIME", 8e-5);
    static const bool kCal = knob("PJ_OBOE_PRIME_CAL", 0) > 0;
    if (learningBare() && !kCal) return 0;
    return kOboe > 0 ? kOboe : 0;
  }
  if (own > 0 || note < 0 || std::strcmp(inst_.family, "clarinet") != 0) return own;
  static const double kClar = knob("PJ_CLAR_PRIME", 1e-4);
  const NoteInfo* i = info(note);
  return i && i->harmonic >= 2 ? kClar : 0;
}

// How a slur from `from` to the note now is played: as practised (src/slurs.h: the gesture kept
// for applyNote), else the old way. A slur found unplayable is tongued lightly ("du").
ReedPlayer::Attack ReedPlayer::slurPlan(int from, Attack a, bool plain) {
  ringing_ = practised_ = false;
  ringT_ = kRingT_;
  slurWhy_ = "", slurFrom_ = from;
  const bool trill = trillSense_.at(from, note_, sinceOn_);
  if (a != kSlur || bag_ || !plain || from < 0 || from == note_) return a;
  if (const double lr = leapRing(from, note_, 0); lr > 0) {  // (the clarinet's leap down, the bassoon's slur into its tenor: above)
    ringing_ = true;
    ringT_ = lr;
    slurWhy_ = " (a slur: the leap's tongue)";
    return kDu;
  }
  static const bool kClarLeapDown = knob("PJ_CLAR_LEAP_DOWN", 1) > 0;
  static const bool kOboeTopSlur = knob("PJ_OBOE_TOP_TOUCH", 1) > 0;
  const auto clarDownTouch = [&]() -> bool {
    if (!kClarLeapDown || std::strcmp(inst_.family, "clarinet") != 0 || from - note_ < 8) return false;
    const NoteInfo *aInfo = info(from), *bInfo = info(note_);
    return aInfo && bInfo && aInfo->harmonic > bInfo->harmonic && bInfo->harmonic == 1;
  };
  static const bool kOboeWideSlur = knob("PJ_OBOE_WIDE_SLUR", 1) > 0;
  const auto oboeTopTouch = [&]() -> bool {
    return kOboeTopSlur && std::strcmp(inst_.family, "oboe") == 0 && note_ >= 84 && from < note_;
  };
  const auto oboeWideTouch = [&]() -> bool {
    return kOboeWideSlur && std::strcmp(inst_.family, "oboe") == 0 && std::abs(from - note_) >= 10;
  };
  if (slurGesture(ways_, from, note_, std::clamp(dyn_ + breathCtl_ + velDynTarget_, 0.0, 1.0), &gesture_, sinceOn_, trill)) {
    if (gesture_.fails) {
      slurWhy_ = " (a slur: none playable was found)";
      if (clarDownTouch()) {
        ringing_ = true;
        ringT_ = std::max(ringT_, 0.018);
      } else if (oboeTopTouch()) {
        ringing_ = true;
        ringT_ = std::max(ringT_, 0.010);
      } else if (oboeWideTouch()) {
        ringing_ = true;
        ringT_ = std::max(ringT_, 0.008);
      }
      return kDu;
    }
    practised_ = true;
    if (gesture_.tongue <= 0) return kSlur;
    slurWhy_ = " (a slur: practised with the tongue)";
    ringing_ = true;
    ringT_ = gesture_.tongue;
    return kDu;
  }
  if (clarDownTouch()) {
    // (PJ_CLAR_LEAP_DOWN=1, OrchestraReview Flute/Clarinet #8: wide downward slurred leaps >= 8
    // semitones from clarion/altissimo into chalumeau use an 18 ms light tongue damping touch to clear
    // the upper-register standing wave so the note lands on its fundamental, not its twelfth; 0: prior.)
    slurWhy_ = " (a slur: the clarinet's way down)";
    ringing_ = true;
    ringT_ = std::max(ringT_, 0.018);
    return kDu;
  }
  if (oboeTopTouch()) {
    // (PJ_OBOE_TOP_TOUCH=1, OrchestraReview L73: upward unpractised oboe slur into C6+ (e.g. Bb5->C6)
    // gets a 10 ms crisp tongue reset so C6 does not crack; 0 restores prior.)
    slurWhy_ = " (a slur: the oboe's top)";
    ringing_ = true;
    ringT_ = std::max(ringT_, 0.010);
    return kDu;
  }
  if (oboeWideTouch()) {
    // (PJ_OBOE_WIDE_SLUR=1, OrchestraReview Oboe #6: unpractised octave-plus oboe/English horn slurs
    // get an 8 ms crisp tongue reset to settle within < 60 ms and +-10 c; 0 restores prior.)
    slurWhy_ = " (a slur: the oboe's wide ones)";
    ringing_ = true;
    ringT_ = std::max(ringT_, 0.008);
    return kDu;
  }
  ringing_ = rings(from, note_);
  // (PJ_SOPSAX_OCT_SLUR=1, OrchestraReview L74: soprano sax loud downward octave slur (e.g. C5->C4
  // at v90-100) uses an 18 ms tongue touch instead of 8 ms to clear the upper octave; 0 restores 8 ms.)
  static const bool kSopOct = knob("PJ_SOPSAX_OCT_SLUR", 1) > 0;
  if (kSopOct && ringing_ && std::strcmp(inst_.name, "soprano-sax") == 0 && from - note_ == 12 && keyVel_ >= 80)
    ringT_ = std::max(ringT_, 0.018);
  if (ringing_) slurWhy_ = " (a slur: down onto a subharmonic)";
  return ringing_ ? kDu : kSlur;
}

// The double reeds' "du" in a line (PJ_REED_DU; 0: one touch for every reed, as before 2026-12-14), as the owner plays
// it: the air one stream, the tongue only a valve, so the touch narrows the slit and damps the reed but never seals it
// (the tongue on the lower blade's edge, not into the opening; on the oboe the tip on the reed's tip), and its release
// neither pops nor accents. By register, from the sounding pitch (between F2 and G3 the two blended):
//   - low (F2 and under): a broad, soft "du" on warmer, slower air: a longer, gentler touch that leaves more air
//     through, a slower release, the breath eased a little through it, so the reed does not chirp up an octave;
//   - tenor and high (G3 and over, the oboe's whole compass): a very light, quick stroke, the "tu"/"tu" shape firmer:
//     the lips a shade firmer through the release, so the note does not sag flat.
// The column is still sounding, so the du is not a start: it takes the embouchure practised for the slur between the two
// (As the code stands the two helps to the embouchure named above, the breath eased in the low register and the lips
// firmer in the high, are off: PJ_REED_DU_EASE and PJ_REED_DU_LIP are 0 by default; the tongue's floor, hold and
// release differ by register as said.)
// notes (src/slurs.h: the breath, the lips, the fingers' lead), with the touch above on top, and not the start practised
// from silence (attackGesture), whose push of the breath sent the bassoon's vented A3 and Bb3 into the wrong regime (up to
// 65 c flat, or an octave's half partials) in a fast Baroque run. A "tu" in a line does the same with a full closure
// (PJ_REED_LINE_TU). A du with no slur practised (or none found playable) starts as before.
// (By the practised ways: the oboes and the bassoons of one design. Not the English horn and the contrabassoon, whose
// registers lie elsewhere and whose du was not listened to.)
bool ReedPlayer::duOn() const {
  static const bool kOn = knob("PJ_REED_DU", 1) > 0;
  static const bool kWide = knob("PJ_REED_DU_WIDE", 0) > 0;
  if (kWide && kOn && !bag_ && (std::strcmp(inst_.family, "oboe") == 0 || std::strcmp(inst_.family, "bassoon") == 0)) return true;
  return kOn && !bag_ && (std::strcmp(startWays_, "oboe") == 0 || std::strcmp(startWays_, "bassoon") == 0);
}

void ReedPlayer::duShape() {
  duLegato_ = false;
  if (!duOn() || note_ < 0) return;
  static const double kFloorLo = std::clamp(knob("PJ_REED_DU_FLOOR_LO", 0.35), 0.0, 1.0), kFloorHi = std::clamp(knob("PJ_REED_DU_FLOOR_HI", 0.3), 0.0, 1.0);
  static const double kHoldLo = knob("PJ_REED_DU_HOLD_LO", 0.004), kHoldHi = knob("PJ_REED_DU_HOLD_HI", 0.0012);
  static const double kRelLo = knobFrom("PJ_REED_DU_REL_LO", 0.012, 0, true, "a time"), kRelHi = knobFrom("PJ_REED_DU_REL_HI", 0.003, 0, true, "a time");
  static const double kEase = knob("PJ_REED_DU_EASE", 0.0), kLip = knob("PJ_REED_DU_LIP", 0.0);
  const double u = std::clamp((note_ - 41) / 14.0, 0.0, 1.0);  // (0 at F2 and under, 1 at G3 and over)
  tongueFloor_ = kFloorLo + u * (kFloorHi - kFloorLo);
  tongueClosed_ = kHoldLo + u * (kHoldHi - kHoldLo);
  tongueRelease_ = kRelLo + u * (kRelHi - kRelLo);
  if (!duSlur_) {
    // (no slur practised into it, or none found playable: the note starts as practised from silence; PJ_REED_DU_STILL s
    // (0: off) holds the tongue on the reed first, for a legato step with no playable slur. Not yet heard: in the runs
    // measured every such du followed a gap, so it never played)
    static const double kStill = knob("PJ_REED_DU_STILL", 0.0);
    if (kStill > 0 && duStill_) tongueFloor_ = 0, tongueClosed_ = std::max(tongueClosed_, kStill);
    return;
  }
  duLegato_ = true;
  // (the air eased in the low register, the lips firmer in the high, on the slur's own breath and lips)
  slurAir_ -= kEase * (1 - u);
  slurLip_ += kLip * u;
}

// The fingering of a key: the design's, or PJ_HOLES' on every note (its graces, a clarinet's bend and a saxophone's fall
// go over the design's own fingerings and come back to this).
const char* ReedPlayer::holesOf(int key) const {
  // PJ_HOLES: any fingering (experiments).
  // (read once and held to the fingerings' letters, as PJ_TRYFINGER is: anything else is said and not played)
  static const std::string kHoles = [] {
    std::string h = knobWord("PJ_HOLES");
    if (h.find_first_not_of("oxh123456789") != std::string::npos) {
      std::fprintf(stderr, "PJ_HOLES=%s: not a fingering (o, x, h, 1 .. 9 for each hole): ignored\n", h.c_str());
      h.clear();
    }
    return h;
  }();
  // (its length the instrument's holes' count: a short pattern would leave the top holes open and a long
  // one cut, both without a word -- said and the design's fingering used, lens review T9ea02b18)
  if (!kHoles.empty()) {
    if (holesFit_ < 0) {
      holesFit_ = int(kHoles.size()) == inst_.design->nHoles;
      if (!holesFit_) {
        static std::mutex mu;
        static std::set<std::string> said;  // (once for each instrument, not for every voice of a file)
        std::lock_guard<std::mutex> lock(mu);
        if (said.insert(inst_.name).second)
          std::fprintf(stderr, "PJ_HOLES=%s: %zu holes, %s has %d: not understood, the design's fingering used\n",
                       kHoles.c_str(), kHoles.size(), inst_.name, inst_.design->nHoles);
      }
    }
    if (holesFit_) return kHoles.c_str();
  }
  return info(key)->holes;
}

void ReedPlayer::applyNote(Attack a) {
  reed_.setGlide(takeHoleGlide());
  const char* holes = holesOf(note_);
  const double fingerSpeed = std::exp2((keyVel_ - 64) / 63.0) * (practised_ ? gesture_.fingers : 1);
  leadLeft_ = 0;
  tongueFloor_ = 0;
  // (from a rest the mouth is set anew: what a voiced note before it left is not this one's. A note soon after keeps it:
  // the column still rings)
  if (!blowing_ && sinceOff_ > 0.1) voiceLeft_ = 0;
  if (!practised_) {  // (the last note's practised gesture is not this one's; a start's own is set below)
    slurAir_ = slurLip_ = slurDip_ = setFirm_ = setFocus_ = setVowel_ = setVowelAt_ = 0;
    sinceSlur_ = 1e9;
  }
  if (practised_) {
    slurAir_ = gesture_.air;
    slurLip_ = gesture_.lip;
    slurDip_ = gesture_.dip;
    slurAirT_ = std::max(1e-3f, gesture_.airT);
    slurLipT_ = std::max(1e-3f, gesture_.lipT);
    slurDipT_ = std::max(1e-3f, gesture_.dipT);
    setFirm_ = gesture_.firm;
    setFocus_ = gesture_.focus;
    setVowel_ = gesture_.vowel;
    setVowelAt_ = gesture_.vowelAt;
    setT_ = std::max(1e-3f, gesture_.setT);
    sinceSlur_ = 0;
    if (gesture_.tongue > 0) tongueFloor_ = std::clamp(double(gesture_.floor), 0.0, 1.0);
  }
  if (practised_ && gesture_.lead > 0) {  // the lips and the breath first: the fingers follow
    leadLeft_ = gesture_.lead;
    leadHoles_ = holes;
    leadSpeed_ = fingerSpeed;
  } else {
    reed_.setHoles(holes, fingerSpeed);
  }
  const bool practised = practised_;
  practised_ = false;
  blowing_ = true;
  duLegato_ = false;  // (duShape, for a du)
  if (!gliding()) {
    earCorr_ = 0;
    // (PJ_OBOE_LIP_PRESET=1, OrchestraReview Oboe/Bassoon #2: pre-place the oboe/English horn lips
    // from the calibrated startOff/earSlope map on tongued starts so notes speak on pitch from the
    // release of the tongue instead of starting flat and snapping late; 0 restores zero pre-set.)
    static const bool kOboePreset = knob("PJ_OBOE_LIP_PRESET", 1) > 0;
    // (PJ_SAX_LOW_TUNE=1: the same for the lowest four notes of the soprano, alto and tenor saxophone, whose calibrated
    // starts lie off the note they settle on; 0: no pre-set. Not the baritone: its low notes' starts are its joint's and
    // its own ring's, PJ_BARI_JOINT and PJ_BARISAX_LOW.)
    static const bool kSaxLowTune = knob("PJ_SAX_LOW_TUNE", 1) > 0;
    const bool isOboePre = kOboePreset && std::strcmp(inst_.family, "oboe") == 0;
    const bool isSaxLow = kSaxLowTune && std::strcmp(inst_.family, "sax") == 0 &&
                          std::strcmp(inst_.name, "baritone-sax") != 0 &&
                          note_ - (inst_.lo + inst_.transpose) <= 3;
    if ((isOboePre || isSaxLow) && ear_ && !bag_ && a != kSlur && !learningBare()) {
      const double lo = dynLo[note_], hi = std::max(lo, dynHi[note_]);
      const double d0 = std::clamp(dyn_ + breathCtl_ + velDynTarget_, lo, hi);
      const double u = hi > lo ? std::clamp((d0 - lo) / (hi - lo), 0.0, 1.0) * (Calibration::kOffs - 1) : 0;
      const int k = std::min(int(u), Calibration::kOffs - 2);
      const double off0 = startOff[note_][k] + (u - k) * (startOff[note_][k + 1] - startOff[note_][k]);
      const double sl0 = earSlope[note_][k] + (u - k) * (earSlope[note_][k + 1] - earSlope[note_][k]);
      const double lim = isOboePre ? 0.18 : 0.14;
      if (std::fabs(sl0) > 20.0 && std::fabs(off0) > 2.0)
        earCorr_ = std::clamp(-off0 / sl0, -lim, lim);
    }
  }
  earClock_ = 0;
  heardAge_ = 1e9;  // (nothing heard of this note yet: the ear begins earStart in, and heard_ is still the last one's)
  lastCross_ = -1;
  switch (a) {
    case kSlur:
      // (a practised start's slow or quick breath is the start's alone: left on, the trumpet's
      // soft E3, begun on a breath 4.8 times slower, slurred to B3 on that slow breath and
      // landed 47 c flat)
      lungAttack_ /= riseX_;
      riseX_ = 1;
      // (traced here, before the return: the trace at the end is past this case, and slurred starts are
      // the very ones the comments say fall an octave, lens review T7e78fc02; the ear's correction with
      // them, lens review T3b594c12)
      if (tracing()) {
        if (!practised) std::fprintf(stderr, "%s: slur from %d, none practised (%s), earCorr %+.3f\n", traceHead().c_str(), slurFrom_, ways_, earCorr_);
        else
        std::fprintf(stderr, "%s: slur from %d as practised (%s), floor %.2f rise %.4f push %+.3f/%.3f lip %+.3f/%.3f vowel %.2f earCorr %+.3f\n",
                     traceHead().c_str(), slurFrom_, ways_, tongueFloor_, lungAttack_, slurAir_, slurAirT_, slurLip_, slurLipT_, setVowel_, earCorr_);
      }
      return;
    case kBreath:  // the reed starts on the breath alone: a slow push, no tongue (but a leap's, leapRing below; the push as practised)
      tongueClosed_ = 0;
      tongueRelease_ = 0.001;
      lungAttack_ = bag_ ? 0.015 : 0.040;  // (the bag is full: the arm's squeeze)
      break;
    case kDu:  // a light touch of the tongue on the reed
      tongueClosed_ = ringing_ ? ringT_ : 0.002;
      tongueRelease_ = 0.006;
      lungAttack_ = 0.008;
      if (!ringing_) duShape();
      break;
    case kTu:
    case kAccent: {  // the tongue rests on the reed while the mouth fills, then leaves it
      const double v = keyVel_ / 127.0;
      tongueClosed_ = 0.006;
      tongueRelease_ = 0.002 + 0.010 * (1 - v);
      lungAttack_ = 0.006 * std::exp2((64 - keyVel_) / 40.0);
      if (duSlur_) duLegato_ = true, tongueFloor_ = 0;  // (a "tu" in a line on the slur's embouchure: duShape)
      break;
    }
  }
  // The start as practised for this note (src/slurs.h): the tongue, the breath, the lips' set.
  // (Not the bag's piper, nor a slur's own touch of the tongue.)
  riseX_ = 1;
  AttackGesture ag, tone;
  const double startDyn = std::clamp(dyn_ + breathCtl_ + velDynTarget_, 0.0, 1.0);
  // (PJ_BARI_PLAIN, 0; 1: the baritone's C#2, D2, E2 and F2 started plain. Their starts practised on the old lower
  // joint (src/reed.cc, PJ_BARI_JOINT), where they stood sharp, held the lips loose and the breath slow; on the new
  // joint C#2 took 200 ms to speak at every velocity with them and E2 re-tongued went to its octave. Practised again
  // on the new joint 2026-12-13 (tools/slurs.py attacks and tongued, PJ_PRACTICE_KEYS=37..41), its starts' rows are
  // theirs again.)
  static const bool kPlain = knob("PJ_BARI_JOINT", 1) > 0 && knob("PJ_BARI_PLAIN", 0) > 0;
  const int fromLo = note_ - (inst_.lo + inst_.transpose);
  const bool unpractised = kPlain && fromLo >= 0 && fromLo <= 4 && fromLo != 2 && std::strcmp(inst_.name, "baritone-sax") == 0;
  const bool startRow = !bag_ && !ringing_ && !unpractised && !duLegato_ && attackGesture(startWays_, note_, startDyn, &ag);
  bool started = startRow, toneRow = false;
  const int cameFrom = toneFrom_;
  // (... a tongued leap down out of the clarinet's clarion, into the bassoon's tenor: the tongue on the reed till the column is still)
  const double leap = a != kSlur && !ringing_ && toneFrom_ >= 0 ? leapRing(toneFrom_, note_, toneGap_) : 0;
  // (... and out of the note before, as practised for the interval: tools/slurs.py tongued. Not the clarinet's leap
  // out of the altissimo by the interval's general row (PJ_CLAR_LEAPTONES, 0; 1: as before 2026-12-13): no key over
  // its Bb5 was practised, and the general row is the old compass's way: the leap of a sixth down's (release x1.8, the
  // breath -30 % at the start) let Bb5 after G6 fall to its twelfth below at every start of a phrase alone (v64).)
  static const bool kLeapTones = knob("PJ_CLAR_LEAPTONES", 0) > 0;
  const NoteInfo* fromInfo = leap > 0 ? info(toneFrom_) : nullptr;
  const bool leapPlain = !kLeapTones && fromInfo && fromInfo->harmonic >= 3 && std::strcmp(inst_.family, "clarinet") == 0;
  if (!bag_ && !ringing_ && !unpractised && !leapPlain && !duLegato_ && toneGesture(startWays_, toneFrom_, note_, startDyn, toneGap_, &tone)) {
    addTone(&ag, tone);
    started = toneRow = true;
  }
  if (leap > 0) tongueClosed_ = std::max(tongueClosed_, leap), tongueFloor_ = 0;  // (sealed: a "du"'s open floor let the reed sing on)
  toneFrom_ = -1;  // (a slur's touch of the tongue, or a note from the stack, is not one)
  if (started) {
    tongueRelease_ *= ag.release;
    lungAttack_ *= ag.rise;
    riseX_ = ag.rise;
    slurAir_ = ag.push;
    slurAirT_ = std::max(1e-3f, ag.pushT);
    slurLip_ = ag.lip;
    slurLipT_ = std::max(1e-3f, ag.lipT);
    slurDip_ = 0;
    setFirm_ = ag.firm;
    setFocus_ = 0;
    setVowel_ = ag.vowel;
    setVowelAt_ = ag.vowelAt;
    setT_ = std::max(1e-3f, ag.setT);
    sinceSlur_ = 0;
  }
  // (the syllable's consonant, Performer::setSyllable: a "d" slower, a "t" quicker)
  tongueRelease_ *= std::exp(-0.6 * sylHard_);
  lungAttack_ *= std::exp(-0.4 * sylHard_);
  tongueRelease_ *= std::max(0.1, 1 + 0.15 * wander_ * urand());
  lungAttack_ *= std::max(0.1, 1 + 0.15 * wander_ * urand());
  // A double-tongued run's back syllable, "ku" detached, "gu" legato (the director's kCueTongue, PJ_REED_DOUBLE): the back
  // of the tongue rises to the palate and shuts the mouth there, the tip leaving the reed alone. So the reed is not
  // stopped and damped as by the tip's "tu"; the air stops behind the mouth, and the whole mouth before the reed, larger
  // than the tip's (PJ_REED_KU_MOUTH, x the mouth's volume), drains through the reed while the back is shut and fills
  // again from the lungs when it opens. The back of the tongue is heavier and slower than the tip: it closes over
  // PJ_REED_KU_CLOSE s, opens over PJ_REED_KU_SLOW x the tip's release, and seals less well (PJ_REED_KU_LEAK mm^2 of the
  // airway left open; a legato "gu" PJ_REED_GU_LEAK). Left so, the ku is the softer syllable (measured in a fast run, the
  // ku -1.1 dB under the tu on the oboe and its colour 24 % brighter, -1.4 dB on the bassoon); the player evens it to the
  // "tu": held closed PJ_REED_KU_HOLD x the tip's, a push of the breath as it opens (PJ_REED_KU_PUSH, the bassoon's
  // PJ_BSN_KU_PUSH) and the lips (PJ_REED_KU_LIP, PJ_BSN_KU_LIP). So evened the oboe's ku is -0.45 dB, 8 % brighter and
  // +1 c, the bassoon's -0.8 dB (2026-12-14).
  // (Not on a leap that needs the tongue on the reed, leapRing: the tip takes that note.)
  if (backClock_ < 1e8) reed_.setMouth(1);  // (one still opening: the mouth its own again)
  backClock_ = 1e9;
  if (backNote_ && !ringing_ && leap <= 0 && (a == kDu || a == kTu || a == kAccent)) {
    const bool bsn = std::strcmp(inst_.family, "bassoon") == 0;
    static const double kClose = knobFrom("PJ_REED_KU_CLOSE", 0.003, 0, false, "a time"), kSlow = knobFrom("PJ_REED_KU_SLOW", 1.0, 0, true, "a time's factor");
    static const double kFloor = std::min(1.0, knobFrom("PJ_REED_KU_LEAK", 0.5, 0, false, "an area") / 150), kGuFloor = std::min(1.0, knobFrom("PJ_REED_GU_LEAK", 1.0, 0, false, "an area") / 150);  // (mm^2 of the airway's 150)
    static const double kMouth = knob("PJ_REED_KU_MOUTH", 1.3), kHold = knobFrom("PJ_REED_KU_HOLD", 3.0, 0, false, "a time's factor");
    static const double kPushO = knobFrom("PJ_REED_KU_PUSH", 0.08, -1, true, "a push"), kLipO = knob("PJ_REED_KU_LIP", 0.0);
    static const double kPushB = knobFrom("PJ_BSN_KU_PUSH", 0.1, -1, true, "a push"), kLipB = knob("PJ_BSN_KU_LIP", 0.0);
    backClose_ = kClose;
    backHeld_ = kHold * tongueClosed_;
    backRelease_ = kSlow * tongueRelease_;
    backFloor_ = a == kDu ? kGuFloor : kFloor;
    backMouth_ = kMouth;
    backPush_ = bsn ? kPushB : kPushO;
    backLip_ = bsn ? kLipB : kLipO;
    tongueClosed_ = 0;
    tongueRelease_ = 1e-6;
    backClock_ = 0;
  }
  backNote_ = false;
  tongueClock_ = 0;
  sinceOn_ = 0;
  primePending_ = primeOf(note_) > 0;
  // (A saxophone's voiced note that holds only at the hardest breath the calibration tries, 1.3 of the plain and over: that
  // breath shuts the resting reed, and pushed in at once it did: the soprano's sounding D6, tongued, was silent for
  // 0.25 s and more, or to its end, in every start tried, growing out of the arithmetic's noise; slurred into it spoke.
  // Rising over PJ_SAX_VOICERISE s (0.04) the breath passes where the reed still swings: it speaks within 0.05 s from
  // all nine. Not on the others: the alto's F#6 then fell in 6 of 18. 0: as before 2026-12-20. Lens review Tc6c59573.)
  static const double kVoiceRise = knob("PJ_SAX_VOICERISE", 0.04);
  if (kVoiceRise > 0 && !learningBare() && std::strcmp(inst_.family, "sax") == 0 && voicedNote(note_) && pressTrim[note_] > 1.29)
    if (const double r0 = lungAttack_; r0 > 0 && r0 < kVoiceRise) {
      lungAttack_ = kVoiceRise;
      riseX_ *= kVoiceRise / r0;  // (the start's alone: a slur after it takes it off)
    }
  // (A voiced note's start rung, primeOf: the mouth set at the note before the tongue leaves, not still on its way
  // there. Otherwise the ring met a resonance still gliding in from where the mouth rested (4 ms, src/reed.cc; the
  // ring comes 6 ms after the key): from a rest the clarinet's written F6 then spoke in a weak state, 10 dB under its
  // own, and fell to the chalumeau over 0.15 s (from a soft key in 3 of 28 ways), once the ring was at the sounding pitch
  // (saxstart's PJ_PRIME_SOUNDING). The calibration never met it: each trial starts afresh, the mouth set at once
  // (Tube::settle). PJ_REED_VOICESNAP=0: as before.)
  static const bool kSnap = knob("PJ_REED_VOICESNAP", 1) > 0;
  voiceSnap_ = kSnap && primePending_ && voicedNote(note_);
  // (PJ_REED_TONGUE_TRACE=1: each start's tongue and breath, on stderr; slurred starts trace at their
  // case above, lens review T7e78fc02. The ear's correction with them, lens review T3b594c12.)
  if (tracing())
    std::fprintf(stderr, "%s v%d (asked %d): %s%s from %d closed %.4f release %.4f floor %.2f rise %.4f push %+.3f/%.3f lip %+.3f/%.3f vowel %.2f earCorr %+.3f start %d interval %d (%s) duslur %d back %d\n",
                 traceHead().c_str(), keyVel_, askedVel_, a == kSlur ? "slur" : a == kBreath ? "breath" : a == kDu ? "du" : a == kTu ? "tu" : "accent", slurWhy_, cameFrom,
                 backClock_ == 0 ? backHeld_ : tongueClosed_, backClock_ == 0 ? backRelease_ : tongueRelease_, backClock_ == 0 ? backFloor_ : tongueFloor_,
                 lungAttack_, slurAir_, slurAirT_, slurLip_, slurLipT_, setVowel_, earCorr_, int(startRow), int(toneRow), startWays_, int(duSlur_), int(backClock_ == 0));
  slurWhy_ = "";
}

void ReedPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  const ReedParams& rp = inst_.design->reed;
  // (The bag's ear: an ensemble's chord tuning (Performer::setTuning) turns it on, and it settles
  // the chanter's slurred notes (a deaf chanter held B4 -26 c after C#5, C#5 +66 after F#5, where
  // they started in tune from rest); it aims at the chanter's just scale (chanterJustCents), not
  // equal temperament, which it drew every note to before 2026-12-04. PJ_BAGPIPE_DEAF=1: no ear.)
  static const bool kDeaf = knob("PJ_BAGPIPE_DEAF", 0) > 0;
  if (bag_ && kDeaf) ear_ = false;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    const double bdt = m / fs_;
    tick(bdt);
    if (leadLeft_ > 0 && (leadLeft_ -= bdt) <= 0 && note_ >= 0) reed_.setHoles(leadHoles_, leadSpeed_), glissFing_ = note_;
    sinceSlur_ += bdt;
    if (graceLeft_ > 0 && (graceLeft_ -= bdt) <= 0 && note_ >= 0) {
      if (++graceIdx_ < graceN_) {
        reed_.setHoles(info(graceSeq_[graceIdx_])->holes, 2);
        graceLeft_ = graceDur_[graceIdx_];
      } else {
        graceN_ = graceIdx_ = 0;
        reed_.setHoles(holesOf(note_), 2);
      }
    }
    if (gliding()) glideEar();
    if (ear_ && note_ >= 0) earClock_ += bdt;
    {  // wander: breath support (~1 Hz), lips (~2 Hz)
      wanderOn(bdt);
    }
    followVelocity(bdt);
    // (the back syllable's valve at the palate now, 1 open; its weight, 1 from its closing to its opening, fading after)
    double back = 1, backW = 0;
    if (backClock_ < 1e8) {
      const double t = backClock_, open = backClose_ + backHeld_;
      back = t < backClose_ ? 1 - (1 - backFloor_) * t / backClose_
             : t < open     ? backFloor_
                            : backFloor_ + (1 - backFloor_) * std::min(1.0, (t - open) / backRelease_);
      backW = t < open + backRelease_ ? 1 : std::exp(-(t - open - backRelease_) / 0.02);
      reed_.setMouth(1 + (backMouth_ - 1) * backW);
      if (backW < 1e-3) backClock_ = 1e9, reed_.setMouth(1);
    }
    Embouchure e = reed_.embouchure();
    double lungTarget = 0;
    // Vibrato, fading in after 300 ms: the breath, or the jaw (rp.vib = 1).
    // (performer.h: Vibrato, a rotating complex number, breathing.)
    const double sv = turnVibrato(bdt);  // (with the director's delay, where there is one: src/windplayer.h)
    // (A clarinet, rp.vib < 0, plays straight: classical clarinettists use none; a file's mod
    // wheel asks it for one, and in a jazz piece (or folk/klezmer/maqam under PJ_CLAR_FOLK_VIB,
    // default 1; OrchestraReview Flute #13) it plays the vibrato the director plans, from the jaw,
    // as the New Orleans, swing and klezmer clarinettists do.)
    static const bool kShehnaiIdiom = knob("PJ_SHEHNAI_IDIOM", 1) > 0;
    static const bool kClarFolk = knob("PJ_CLAR_FOLK_VIB", 1) > 0;
    const bool clarVib = !bag_ && (jazzPiece() || (kClarFolk && (tunedToMaqam() || iqaPiece().on || flamencoPiece() || tangoPiece())));
    const bool clarinet = std::strcmp(inst_.family, "clarinet") == 0;
    const bool straight = (rp.vib < 0 && !clarVib) || (shehnai_ && kShehnaiIdiom);
    double vib = straight ? wheelVibratoDepth() : vibratoDepth();
    // (Orchestral double-reed vibrato by school, PJ_REED_VIB_SCHOOL: auto (default), french/modern (1),
    // viennese (2: straight tone, wheel only), baroque (3: light ornament), off (0: legacy).
    // OrchestraReview Oboe/EH/Bassoon #5: long oboe/EH/bassoon notes bloom with intensity-led breath
    // vibrato even without a director reading in French/modern style, or play straight in Viennese.)
    const bool orchDbl = !bag_ && (std::strcmp(inst_.family, "oboe") == 0 ||
                                   std::strcmp(inst_.family, "bassoon") == 0);
    if (orchDbl && !straight_) {  // (setWander(0), setStraight: a steady tone to measure)
      static const int kSchool = [] {
        const std::string s = knobWord("PJ_REED_VIB_SCHOOL");
        if (s.empty() || s == "auto") return -1;
        if (offWord(s.c_str())) return 0;
        if (s == "french" || s == "modern" || s == "1") return 1;
        if (s == "viennese" || s == "2") return 2;
        if (s == "baroque" || s == "3") return 3;
        std::fprintf(stderr, "PJ_REED_VIB_SCHOOL=%s not understood (auto, off or 0, french or modern or 1, viennese or 2, baroque or 3; the oboes and bassoons): auto used\n", s.c_str());
        return -1;
      }();
      const int effSchool = kSchool >= 0 ? kSchool
                            : std::strcmp(inst_.name, "wiener-oboe") == 0 ? 2
                            : std::strcmp(inst_.name, "baroque-oboe") == 0 ? 3
                                                                           : -1;
      if (effSchool == 2) {
        vib = wheelVibratoDepth();
      } else if (effSchool != 0) {
        const int era = pieceEra();
        const double base = effSchool == 1   ? 0.08
                            : effSchool == 3 ? 0.025
                            : era == 1       ? 0.025
                            : era == 2       ? 0.045
                                             : 0.08;
        const double nat = vibOut() * (base * rp.vibScale) * vib_.depthMul * vib_.env();
        // (the Baroque player's is an ornament: no deeper for the director's asking, only for the file's wheel. Until
        // 2026-12-20 it was a least depth like the others, and a directed vibrato passed whole.)
        if (effSchool == 3) vib = std::max(wheelVibratoDepth(), nat);
        else if (nat > vib) vib = nat;
      }
    }
    // (Jazz ballad saxophone vibrato, PJ_SAX_BALLAD_VIB, default 1: wide, slow, late-blooming jaw
    // vibrato (+-20-30 c at ~5 Hz from ~40% of held notes; OrchestraReview Saxophones #4). 0: as before.)
    const bool isSax = std::strcmp(inst_.family, "sax") == 0;
    if (isSax && !straight_ && jazzPiece() && balladPiece()) {
      static const double kBalVib = knob("PJ_SAX_BALLAD_VIB", 1.0);
      if (kBalVib > 0) {
        const double late = std::clamp((sinceOn_ - 0.35) / 0.55, 0.0, 1.0);
        const double smooth = late * late * (3.0 - 2.0 * late);
        const double bv = vibOut() * (0.048 * kBalVib * rp.vibScale) * vib_.depthMul * smooth;
        if (bv > vib) vib = bv;
      }
    }
    // (Armenian duduk deep slow lip vibrato, PJ_DUDUK_EXPRESS=1, OrchestraReview World p.2518:
    // ~4.1 Hz lip vibrato blooming smoothly over 0.22..0.85 s on held notes in -play (2: always, 0: off).)
    if (duduk_ && !straight_) {
      static const double kDudukExp = knob("PJ_DUDUK_EXPRESS", 1.0);
      if (kDudukExp > 0 && (kDudukExp >= 2.0 || SongClock::get().playing)) {
        const double late = std::clamp((sinceOn_ - 0.22) / 0.63, 0.0, 1.0);
        const double smooth = late * late * (3.0 - 2.0 * late);
        const double dv = vibOut() * (0.075 * std::min(kDudukExp, 1.0) * rp.vibScale) * vib_.depthMul * smooth;
        if (dv > vib) vib = dv;
      }
    }
    // (the clarinet's from the jaw whoever asks: until 2026-12-22 the file's wheel, outside jazz, moved its breath)
    const double jaw = rp.vib < 0 ? (straight && !clarinet ? 0.0 : 1.0) : rp.vib;
    if (note_ >= 0) {
      static const bool kDynFree = knob("PJ_DYNFREE", 0) > 0;  // (diagnosis: the dynamics past the note's calibrated range)
      const double dyn = bag_ ? std::clamp(0.5, dynLo[note_], std::max(dynLo[note_], dynHi[note_]))
                         : kDynFree ? std::clamp(dyn_ + breathCtl_ + velDyn_, 0.0, 1.0)
                                    : std::clamp(dyn_ + breathCtl_ + velDyn_, voicedLo(note_), std::max(voicedLo(note_), dynHi[note_]));
      playedDyn_ = dyn;
      // (A voiced top note, rp.voiceFrom, holds its register over a narrow breath, often its mezzo-forte alone: the
      // dynamics asked past what was found, by the key (voiceOver_) and after it, are given as level, PJ_REED_VOICEGAIN
      // dB per unit of dynamics, as much as the old top notes' level moves with them (14-19 dB over 0 .. 1), so the
      // velocity and the keys' levels (src/gmkeys_data.h) move it too. Without it the alto's F#6 sounded the same
      // from v40 to v120. 0: none.)
      static const double kVoiceGain = knob("PJ_REED_VOICEGAIN", 16);
      static const double kBagHiA = knob("PJ_BAGPIPE_HIA", 1.0);
      // Highland bagpipe chanter high-A (MIDI 81, G#5 80; OrchestraReview World #3): open top bore radiates
      // 9-10 dB weaker than E5; gentle radiation trim brings high A within +-2 dB of E5 (PJ_BAGPIPE_HIA=0: off).
      const double bagTopDb = bag_ && kBagHiA > 0 && note_ >= 80 ? (note_ >= 81 ? 7.5 : 4.0) * kBagHiA : 0.0;
      // Clarinet throat-register A4/Bb4 gentle balance (PJ_CLAR_THROAT_BAL=1, OrchestraReview
      // Flute/Clarinet #2): trim throat Bb (written 70, -2.5 dB) and throat A (69, -1.2 dB) so throat
      // Bb sits naturally 2-4 dB under sounding A4 instead of shouting; 0 restores prior.
      static const bool kClarThroat = knob("PJ_CLAR_THROAT_BAL", 1) > 0;
      const int wnThroat = note_ - inst_.transpose;
      const double clarThroatDb = (kClarThroat && std::strcmp(inst_.family, "clarinet") == 0 && (wnThroat == 69 || wnThroat == 70))
                                      ? (wnThroat == 70 ? -2.5 : -1.2)
                                      : 0.0;
      voiceGainDb_ = bag_ ? bagTopDb
                          : (voicedNote(note_) && !kDynFree
                                 ? kVoiceGain * (voiceOver_ + std::clamp(dyn_ + breathCtl_ + velDyn_, 0.0, 1.0) - dyn)
                                 : 0.0) + clarThroatDb;
      const double lo = noteFrequency(inst_.lo), hi = noteFrequency(rp.pressTop > 0 ? rp.pressTop : inst_.hi);
      const double fw = glideFrequency() * std::exp2(-inst_.transpose / 12.0);
      const double u = std::clamp(std::log(fw / lo) / std::log(hi / lo), 0.0, 1.0);
      const double p0 = rp.press * fastPow(rp.pressHi / rp.press, u);
      // (The attack's accent no higher than the note's loudest calibrated
      // pressure: past it, a low oboe note breaks into its octave and stays.)
      const double hiP = std::exp(kDynP_ * (std::max(dynLo[note_], dynHi[note_]) - dyn));
      static const double kBariLowAtk = knob("PJ_BARISAX_LOW_ACCENT", 1.0);
      // (PJ_BSN_LOW_ACCENT: the bassoon's notes up to F3, 53 (sounding: the contrabassoon's too, its levels measured so), take the attack's accent in the breath at 0.08, not 0.2:
      // pushed as hard as the others a long low fingering answers with its octave; 0: 0.2 there too. The baritone's up
      // to F2, 41, at 0.10, PJ_BARISAX_LOW_ACCENT. Until 2026-12-20 the bassoon's was PJ_BSN_TENOR_GUARD, whose two
      // other parts asked for notes of 72 and up, over every bassoon's top, 71.)
      static const bool kBsnLowAtk = knob("PJ_BSN_LOW_ACCENT", 1) > 0;
      const double atkK = (kBariLowAtk > 0 && note_ <= 41 && std::strcmp(inst_.name, "baritone-sax") == 0) ? 0.10
                          : (kBsnLowAtk && note_ <= 53 && std::strcmp(inst_.family, "bassoon") == 0)     ? 0.08
                                                                                                            : 0.2;
      const double accent = std::min(1 + atkK * velAccent_ * std::exp(-sinceOn_ / 0.05), std::max(1.0, hiP));
      const double open = std::exp(kDynOpen_ * (dyn - 0.5));  // (the bite: above)
      e.lipPress = open;
      if (blowing_)
        lungTarget = open * p0 * std::exp(kDynP_ * (dyn - 0.5)) * pressTrim[note_] * kP_ * pressScale_ * accent *
                     std::max(0.1, 1 + slurAir_ * std::exp(-sinceSlur_ / slurAirT_));
      if (backW > 0 && backPush_ != 0) lungTarget *= 1 + backPush_ * backW;  // (the ku evened: above)
      // The lips: calibrated per note and dynamics; a little looser when loud;
      // the bend; the ear; the jaw vibrato.
      // (a scoop's jaw drop: faster than the ear, so the lips themselves go most of the way; x3 the
      // wheel's lip roll, PJ_SCOOPLIP)
      static const double kScoopLip = knob("PJ_SCOOPLIP", 1.5);
      double lip = coverAt(note_, dyn) * glideCover(note_, dyn) * std::exp(-kDynLip_ * (dyn - 0.5) + kRollLip_ * roll_ + kScoopLip * scoopNow());
      if (ear_) lip *= std::exp(earCorr_);
      lip *= 1 + 0.04 * wander_ * w2b_;
      if (sinceSlur_ < 2) {  // a practised slur's lips (src/slurs.h)
        const double el = std::exp(-sinceSlur_ / slurLipT_);
        lip *= std::exp(slurLip_ * el - slurDip_ * (std::exp(-sinceSlur_ / slurDipT_) - el));
      }
      lip *= 1 + 2 * jaw * vib * sv;
      if (backW > 0 && backLip_ != 0) lip *= std::exp(backLip_ * backW);
      if (note_ >= 0 && std::strcmp(inst_.family, "clarinet") == 0) {
        static const bool kThroatRes = knob("PJ_CLAR_THROAT_RES", 1) > 0;
        const int wn = note_ - inst_.transpose;
        reed_.setThroatRes(kThroatRes && wn >= 67 && wn <= 70 ? 1.0 : 0.0);
      }
      if (duduk_) {
        // Armenian duduk dam tonic drone (PJ_DUDUK_DAM: auto (default: in -play, where the
        // piece's tonic is known), on/1 (always, A3 where no tonic is known), off/0, or a MIDI key 36..72).
        static const int kDamMode = [] {
          const std::string s = knobWord("PJ_DUDUK_DAM");
          if (s.empty() || s == "auto") return -1;
          if (offWord(s.c_str())) return 0;
          if (s == "1" || s == "on" || s == "true" || s == "yes") return 1;
          // (the digits alone, and strtol not atoi: "57x" is not a key and a long run overflows atoi,
          // lens review T4fe47954)
          if (s.find_first_not_of("0123456789") == std::string::npos) {
            const long m = std::strtol(s.c_str(), nullptr, 10);
            if (m >= 36 && m <= 72) return int(m);
          }
          // (until 2026-12-18 anything else, a mistyped "of" too, turned the drone on at A3)
          std::fprintf(stderr, "PJ_DUDUK_DAM=%s not understood (auto, on, off, or a MIDI key 36 .. 72): auto used\n", s.c_str());
          return -1;
        }();
        const SongClock& sc = SongClock::get();
        // Auto mode tracks the piece's tonic in the duduk's low octave D3..C#4 (A -> 57 unchanged;
        // PJ_DUDUK_DAM_TONIC=0 restores fixed A3 57).
        static const bool kDamTonic = knob("PJ_DUDUK_DAM_TONIC", 1) > 0;
        const int autoKey = kDamTonic && sc.tonic >= 0 ? 50 + (sc.tonic - 2 + 12) % 12 : 57;
        // (no tonic known: no drone by itself. Until 2026-12-20 it stood on A3 under whatever the piece was.)
        const bool damOn = kDamMode > 0 || (kDamMode < 0 && sc.playing && (sc.tonic >= 0 || !kDamTonic));
        const int damKey = kDamMode >= 36 ? kDamMode : autoKey;
        // (a drone stays where it is: the voice resampled for the melody's note, a maqam or another concert pitch,
        // took it along, 415's 101 c and each key's own)
        const double damHz = noteFrequency(damKey) * (resampled_ > 0 ? std::exp2(tubeCents(damKey) / 1200.0) / resampled_ : 1.0);
        reed_.setDamDrone(damHz, damOn && (blowing_ || sinceOff_ < 0.8) ? 0.009 : 0.0);
      }
      static const bool kClarGliss = knob("PJ_CLAR_GLISS_BEND", 1) > 0;
      if (note_ >= 0 && kClarGliss && leadLeft_ <= 0 && std::strcmp(inst_.family, "clarinet") == 0) {
        if (std::fabs(roll_) > 0.25) {
          const double bc = bendNow();
          const int target = std::clamp(note_ + int(std::lround(bc / 100.0)), inst_.lo + inst_.transpose, inst_.hi + inst_.transpose);
          if (target != glissFing_ && info(target)) {
            glissFing_ = target;
            reed_.setHoles(info(target)->holes, 0.35);
          }
        } else if (glissFing_ != note_ && info(note_)) {
          // (the wheel back to centre: the fingers follow it home, or the note would keep the gliss's
          // fingering — a bore up to PJ_CLAR_BEND_SEMI semitones off — until the next noteOn)
          glissFing_ = note_;
          reed_.setHoles(holesOf(note_), 0.35);
        }
      }
      // A saxophonist's fingers `at` semitones of `to` away from the note (way: 1 up, -1 down), the jaw with them.
      const auto runTo = [&](double at, int to, int way) {
        const int step = std::min(to, int(at + 0.5));
        if (step != wheelStep_) wheelStep_ = step, reed_.setHoles(info(note_ + way * step)->holes, 2.0);
        const int k = std::min(int(at), std::max(0, to - 1));
        const double c0 = std::log(coverAt(note_ + way * k, dyn)), c1 = std::log(coverAt(note_ + way * std::min(to, k + 1), dyn));
        lip *= std::exp(c0 + (at - k) * (c1 - c0)) / coverAt(note_, dyn);
      };
      // A scoop or a plop the file writes: the note begun with the wheel away from it, the fingers follow it home (General MIDI's
      // two semitones; the lips alone gave 0.3 and were home at once).
      if (wheelInto_ && note_ >= 0 && std::strcmp(inst_.family, "sax") == 0) {
        const int way = roll_ > 0 ? 1 : -1;
        int to = 2;
        while (to > 0 && !info(note_ + way * to)) --to;
        lip *= std::exp(-kRollLip_ * roll_);
        runTo(std::min(double(to), 2 * std::fabs(roll_)), to, way);
        if (std::fabs(roll_) < 0.02) wheelInto_ = false;
      }
      // A saxophone's fall the file writes at a phrase's end (the wheel down 1.5 semitones or more, its time read ahead:
      // kCueFall, src/midifile.cc fallTime): the fingers run down to a fifth (PJ_SAX_FALL_TO, 7 semitones; 0: the lips' bend
      // alone, 25 to 100 c) and are on their way until the key's release, softer as they go, the jaw with them: the brass section's fall.
      static const int kSaxTo = int(std::lround(std::clamp(knob("PJ_SAX_FALL_TO", 7), 0.0, 12.0)));
      const int kUp = int(std::lround(cue_.v[kCueDoit])), way = kUp > 0 ? 1 : -1;  // (1: a doit, the wheel up: the same the other way)
      if ((way < 0 ? kSaxTo : kUp) > 0 && note_ >= 0 && cued_ && cue_.v[kCueFall] > 0 && std::strcmp(inst_.family, "sax") == 0) {
        constexpr double kOff = 0.02;  // (fallTime's)
        if (way * roll_ > kOff && way * wheelWas_ <= kOff && blowing_) wheelAt_ = 0, wheelSecs_ = std::max(0.1, cue_.v[kCueFall] * (way > 0 ? 0.9 : 1.0));
        if (way * roll_ <= kOff && wheelAt_ >= 0) {
          if (wheelStep_ > 0 && info(note_)) reed_.setHoles(holesOf(note_), 1.0);
          wheelAt_ = -1, wheelStep_ = 0;
        }
        if (wheelAt_ >= 0) {
          wheelAt_ += bdt;
          const double x = std::min(1.0, wheelAt_ / wheelSecs_), t = std::pow(x, 1.2);
          const double u = way > 0 ? std::expm1(2.5 * x) / std::expm1(2.5) : t * t * (3 - 2 * t);
          int to = way < 0 ? kSaxTo : kUp;
          while (to > 0 && !info(note_ + way * to)) --to;
          lungTarget *= 1.0 - (way < 0 ? 0.35 : 0.5) * t * t;
          lip *= std::exp(-kRollLip_ * roll_ * u);  // (the wheel's own bend let go as the fingers take it over: the high notes fell 300 c past the fifth)
          const double at = u * to;
          runTo(at, to, way);
        }
      }
      wheelWas_ = roll_;
      if (fallLeft_ > 0) {
        fallLeft_ = std::max(0.0, fallLeft_ - bdt);
        const double fu = 1.0 - fallLeft_ / std::max(1e-3, fallDur_);
        const int step = fu > 0.78 ? 3 : fu > 0.50 ? 2 : fu > 0.22 ? 1 : 0;
        if (step > fallStep_) {
          fallStep_ = step;
          if (const NoteInfo* fi = info(note_ - step)) reed_.setHoles(fi->holes, 2.0);
        }
        lip *= std::exp(-0.55 * fu);
        lungTarget *= std::max(0.15, 1.0 - 0.72 * fu * fu);
        if (fallLeft_ <= 0) {
          blowing_ = false;
          sinceOff_ = 0;
          released();
        }
      }
      if (sobLeft_ > 0) {
        sobLeft_ = std::max(0.0, sobLeft_ - bdt);
        const double su = 1.0 - sobLeft_ / std::max(sobDur_, 1e-3);
        lip *= std::exp(-0.32 * su * su);
        lungTarget *= std::max(0.18, 1.0 - 0.78 * su * su);
        if (sobLeft_ <= 0) {
          blowing_ = false;
          sinceOff_ = 0;
          released();
        }
      }
      e.reed = lip;
      // The top notes: the lips rolled out (less lip on the blades).
      // (from the compass's old top where it grew past it: the notes built above it take the whole roll, those below
      // keep theirs)
      const int top = (rp.pressTop > 0 ? rp.pressTop : inst_.hi) + inst_.transpose;
      e.reedDamp = fastPow(rp.roll, std::clamp((note_ - (top - 2)) / 2.0, 0.0, 1.0)) * dampTrim[note_];
      e.reedDamp *= std::exp(-kDynDamp_ * (dyn - 0.5));  // (softer, more of the lower lip on it: above)
      if (kColSoft_ > 0) {  // (the saxophone's colour: above)
        const double qr0 = rp.qr * e.reedDamp * std::sqrt(std::clamp(lip, 0.2, 3.0));
        static const double kCap = knob("PJ_SAXC_CAP", 0.4);
        const double frEff = rp.fr * std::pow(std::clamp(lip, 0.2, 3.0), 0.25);
        const double f0 = noteFrequency(note_);
        double soft = std::exp(kColSoft_ * std::max(0.0, 0.5 - dyn));
        if (kCap > 0) soft = std::max(1.0, std::min(soft, kCap * frEff / f0 / qr0));
        e.reedDamp *= soft;
        lungTarget *= (1 + kColComp_ * qr0 * soft) / (1 + kColComp_ * qr0);
      }
      // The set through a practised slur: the lips' damping on the reed, the vowel.
      setNow_ = sinceSlur_ < 8 * setT_ ? std::exp(-(sinceSlur_ / setT_) * (sinceSlur_ / setT_)) : 0;
      e.reedDamp *= std::exp(setFirm_ * setNow_);
      e.tract = setVowel_ * setNow_;
      e.tractHz = noteFrequency(note_) * std::exp2(setVowelAt_);
      if (vowelAmt_ > e.tract) {  // (the syllable's vowel, held through the note)
        e.tract = vowelAmt_;
        e.tractHz = vowelHz_;
      }
      // The top notes built past the compass's old top (rp.voiceFrom, written): the player voices them, the tongue
      // tuning the mouth's resonance to the note, sharp-edged (Chen, Smith & Wolfe 2008: saxophonists' altissimo and
      // palm notes need a vocal-tract peak at the note, as strong as the bore's). The bore's first resonance is the
      // stronger on those fingerings, and the reed fell to it (an octave and more low) at every lip and breath the
      // calibration tries; with the mouth tuned it speaks the note. PJ_REED_VOICING (x the amount; 0: none),
      // PJ_REED_VOICEQ (6, the vowels', did nothing; 30 let the alto's F#6 fall; at 75 the clarinet's written F6 fell
      // slurred up a fifth; the soprano's own 75, rp.voiceQ: at 60 its D#6 fell an octave when slurred into softly, at
      // 90 after a soft note), PJ_REED_VOICEAT (the resonance / the note: at 1 the notes sat 10-20 c flat,
      // at 1.03 the alto's F#6 fell).
      // Leaving a voiced note for one below the voiced notes, the mouth follows the new note and lets go over
      // PJ_REED_VOICEHOLD s: let go at once, a slur from the soprano's written E6 to D6 fell an octave (-1311 c;
      // 0.06 s the same, 0.3 s in tune). Not the clarinet's: the tongue touches its reed out of the altissimo
      // (leapRing), and a mouth tuned to its clarion's top after it kept the column between the two (C#6 -> C6
      // +684 c).
      e.tractQ = 0;
      static const double kV = knob("PJ_REED_VOICING", 1), kQ = knobFrom("PJ_REED_VOICEQ", 0, 0, false, "a quality factor"), kAt = knobFrom("PJ_REED_VOICEAT", 1.015, 0, true, "a frequency ratio");
      static const double kHoldK = knob("PJ_REED_VOICEHOLD", -1);  // (set, these are every instrument's; unset, its own)
      const double kHold = kHoldK >= 0 ? kHoldK : clarinet ? 0.0 : 0.3;
      const bool voiced = voicedNote(note_) && kV > 0;
      if (voiced) voiceLeft_ = kHold;
      else voiceLeft_ = std::max(0.0, voiceLeft_ - bdt);
      if (voiced || voiceLeft_ > 0) {
        const double k = voiced ? 1 : voiceLeft_ / kHold;
        e.tract = std::max(e.tract, std::min(1.0, kV) * k);
        e.tractHz = noteFrequency(note_) * kAt;
        e.tractQ = kQ > 0 ? kQ : rp.voiceQ > 0 ? rp.voiceQ : 60;
        static const double kHiss = knob("PJ_REED_VOICEHISS", -1);
        e.tractHiss = kHiss >= 0 ? kHiss : rp.voiceHiss >= 0 ? rp.voiceHiss : 1;
      }
    }
    if (note_ < 0) voiceLeft_ = 0;  // (a rest: the next note sets the mouth anew)
    // Lungs: a fast push, a slower release.
    fillLungs(bdt, lungTarget);
    tongueClock_ += bdt;
    if (backClock_ < 1e8) backClock_ += bdt;
    sinceOn_ += bdt;
    sinceScoop_ += bdt;
    sinceOff_ += bdt;
    if (reed_.aimed()) aim(bdt);
    e.tongue = tongueClock_ < tongueClosed_ ? 0 : std::min(1.0, (tongueClock_ - tongueClosed_) / tongueRelease_);
    e.tongue = tongueFloor_ + (1 - tongueFloor_) * e.tongue;
    e.tongue *= tongueStop();
    if (primePending_ && note_ >= 0 && tongueClock_ >= tongueClosed_ && (backClock_ > 1e8 || backClock_ >= backClose_ + backHeld_)) {
      // The skilled start: the column set ringing at the note as the tongue
      // leaves (scaled with the breath: a soft start rings it less).
      static const double kPrime = knob("PJ_PRIME", 1.0), kCycles = knob("PJ_PRIMECYC", 4);
      static const bool kSounding = knob("PJ_PRIME_SOUNDING", 1) > 0;
      const double hz = glideFrequency() * (kSounding ? 1.0 : std::exp2(-inst_.transpose / 12.0));
      const double p0 = rp.press * std::pow(rp.pressHi / rp.press, 0.5);
      reed_.prime(kPrime * primeOf(note_) * std::sqrt(std::max(lungTarget, 0.0) / p0), hz, kCycles);
      primePending_ = false;
    }
    // The release: as the breath falls, the lips (and the bag's piper, the
    // fingers' grip on the bag) let the reed close with it. (On the breath
    // alone a reed played near its closing pressure passed its loudest point
    // on the way down: up to 3-4 dB louder after the key was up.)
    if (blowing_) lungHeld_ = lung_;
    else if (lungHeld_ > 0) e.tongue *= std::clamp(lung_ / lungHeld_, 0.0, 1.0);
    flutterTongue(bdt, 1, e.tongue);  // flutter tongue (or a growl)
    // (Blues / R&B / jazz saxophone vocal-cord growl on hard accented notes, PJ_SAX_GROWL, default 1:
    // 25-40 Hz throat modulation blooming after the attack; OrchestraReview Saxophones #4. 0: off.)
    if (isSax && note_ >= 0 && (ampedPiece() || (jazzPiece() && !balladPiece()))) {
      static const double kGrowl = knob("PJ_SAX_GROWL", 1.0);
      const bool hardAccent = keyVel_ >= 112 || (cued_ && cue_.v[kCueAccent] >= 0.75f);
      if (kGrowl > 0 && hardAccent && flutter_ <= 0) {
        const double env = std::clamp((sinceOn_ - 0.03) / 0.06, 0.0, 1.0);
        const double gDepth = std::clamp(0.32 * kGrowl * env, 0.0, 0.6);
        flutterPhase_ += 2 * math::kPi * (flutterRate_ * 1.15) * bdt;
        if (flutterPhase_ > 2 * math::kPi) flutterPhase_ -= 2 * math::kPi;
        e.tongue *= 1.0 - gDepth * 0.5 * (1.0 + std::sin(flutterPhase_));
      }
    }
    vibNow_ = vib * sv, vibWide_ = vib;
    e.lung = lung_ * (1 + (1 - jaw) * vib * sv) * (1 + 0.04 * wander_ * w1b_);
    e.glottis = 1.5e-4 * back;  // (the back syllable's valve: above)
    e.noise = 0.01 * noiseCtl_ * std::exp(-setFocus_ * setNow_);
    e.air = air_ * std::exp(-setFocus_ * setNow_);
    reed_.setEmbouchure(e);
    if (voiceSnap_) reed_.snapTract(), voiceSnap_ = false;  // (the mouth set before the tongue leaves)
    reed_.process(out + i, m);
    airDrawn_ += std::max(0.0, reed_.reedFlow()) * bdt;  // (one reading of the flow in 16 samples: its mean over a few periods)
    {  // (the voiced note's level past its dynamics: above; 30 ms, as a breath moves)
      const double g0 = voiceGain_, vg = note_ >= 0 && voiceGainDb_ != 0 ? std::pow(10.0, voiceGainDb_ / 20) : 1.0;
      voiceGain_ += (1 - std::exp(-bdt / 0.03)) * (vg - voiceGain_);
      if (std::fabs(vg - voiceGain_) < 1e-9) voiceGain_ = vg;  // (there: 1 is left alone again)
      if (g0 != 1 || voiceGain_ != 1)
        for (int j = 0; j < m; ++j) out[i + j] *= float(g0 + (voiceGain_ - g0) * (j + 1) / m);
    }
    // The drones, from the same bag (their level against the chanter's:
    // PJ_DRONE_GAIN).
    if (bag_) {
      static const float kDroneGain = float(knob("PJ_DRONE_GAIN", 0.1));
      static const float kBag = float(knob("PJ_DRONE_BAG", 0.85));
      bool any = false;
      for (Drone& d : drones_)
        if (d.pipe.sounding()) {
          any = true;
          for (int j = 0; j < m; ++j) out[i + j] += kDroneGain * d.pipe.sample(kBag);
        }
      for (Drone& d : drones_)
        if (d.twin.sounding()) {  // (a twin let go fades on its own, even when its slot is taken again)
          any = true;
          for (int j = 0; j < m; ++j) out[i + j] += kDroneGain * d.twin.sample(kBag);
        }
      if (any && note_ < 0) blowing_ = true;
      else if (!any && droneOn_ && note_ < 0) blowing_ = false;  // (the last drone gone quiet)
      droneOn_ = any;
    }
    // (What pitchTrim() learns from the heard pitch, trimHeard_, only under 35 cents of error: past that the note is in
    // another regime, not a length to make up. The lips' own correction, earCorr_, is listen()'s below, within
    // PJ_REEDEARRANGE, 120 cents, or PJ_REED_VOICEEAR.)
    if (note_ >= 0 && (trimNote_ != note_ || earClock_ < 0.06)) {
      trimNote_ = note_;
      trimHeard_ = 0;
    } else if (ear_ && heardNow() && std::fabs(heard_) < 35) {
      const double known = knownCents(true);  // (as pitchTrim reads it back)
      trimHeard_ += (1 - std::exp(-bdt / 0.15)) * (heard_ + earCents_ - known - trimHeard_);
    }
    // The wheel (the lip bend): the ear aims where the lips are taking the note, not back at it; before
    // 2026-12-03 it aimed at the note and undid the bend (a full wheel down: 2-9 c on the saxes). How far
    // the lips can bend a reed (PJ_REEDBEND, 0: the old aim): a sax a semitone down and 40 c up (jazz's
    // lipped bends and falls), the clarinet 200 / 200 c under PJ_CLAR_GLISS_BEND=1 (the default; its
    // PJ_CLAR_BEND_SEMI 2 semitones each way, for Rhapsody in Blue's glissandi) and 60 / 25 with it 0,
    // the shehnai 200 / 120, the double reeds 50 / 25, the duduk 150 / 50 (its pitch "bends a long way
    // with the lips"; lens review Te8545f66).
    // (A voiced top note's neighbouring regime lies a semitone away: the ear listens within PJ_REED_VOICEEAR c of it
    // (90), not kEarRange_. At 120 the soprano's D#6 started from silence softly in -play locked a semitone sharp in
    // 3 of 24 starts, the ear pressing the lips to their limit against it; at 90, none (0 of 72 starts of D#6-F6). At
    // 60 the calibration found the D#6 softer lips (x1.00 for x1.19), and it fell an octave in 5 of 28 ways. Not
    // the clarinet: its altissimo starts further off, and at 90 its written F6 fell to the chalumeau from a soft key
    // in 7 of 28 ways, at 120 in none.)
    static const double kVoiceEar = knob("PJ_REED_VOICEEAR", 90);
    const double range = note_ >= 0 && voicedNote(note_) && kVoiceEar > 0 &&
                                 std::strcmp(inst_.family, "clarinet") != 0
                             ? std::min(kEarRange_, kVoiceEar) : kEarRange_;
    static const bool kOboeEarFast = knob("PJ_OBOE_EAR_FAST", 1) > 0;  // (the ear in by 45 ms, at the most PJ_REEDEARSTART; 0: that alone)
    const double earStart = (kOboeEarFast && !learningBare() && sinceSlur_ > 0.25 && std::strcmp(inst_.family, "oboe") == 0)
                                ? std::min(kEarStart_, 0.045)
                                : kEarStart_;
    if (ear_ && note_ >= 0 && earClock_ > earStart) {
      static const double kLeadCents = knob("PJ_WIND_LEADING", 1) > 0 ? 7.0 : 0.0;
      const SongClock& sc = SongClock::get();
      const double leadC = !bag_ && kLeadCents > 0 && sc.playing && sc.tonic >= 0 && !tunedToMaqam() &&
                           std::fabs(earCents_) < 0.5 && ((note_ - sc.tonic) % 12 + 12) % 12 == 11 ? kLeadCents : 0.0;
      // (the ear hears the model, before any resampling: only the pipes built at another A, PJ_BAGPIPE_PITCH, move its aim)
      static const double kPipesA = 1200 * std::log2(bagpipePitchHz() / 440.0);
      const double heardBefore = heard_;
      listen(out + i, m, earCorr_, earCents_ + bendNow() + leadC + (bag_ ? chanterJustCents(inst_, note_) + kPipesA : 0), earClock_, 150, 0.05, 0, range);
      // (PJ_REED_TONGUE_TRACE: the time this note sounds where the ear does not follow it, or in no pitch near it)
      if (tracing() && !bag_ && blowing_ && !gliding() && roll_ == 0 && scoopNow() == 0 && earClock_ > 0.1 && !heardNow()) {
        strayT_ += bdt;
        strayErr_ = heardBefore;  // (the last pitch it heard near the note)
      }
    }
    if (duduk_)  // (the companion's drone: past the ear, which tunes the melody, and its level not the melody's gain's)
      for (int j = 0; j < m; ++j) out[i + j] += reed_.damSample() / float(std::max(outGain_, 1e-3));
  }
}

}  // namespace pajupilli
