// A player of one instrument: turns keys into fingerings, breath, tongue and
// lips. Written for the flutist (player.h) and the reed player (reedplayer.h), who share these
// controls, the calibration trims and the ear; by now the common base of every instrument's player
// (drums, pianos, strings, choirs, effects: Voice::makePlayer in voice.cc has the roster), so a
// control that every player should answer belongs here, not in the flutist.
#pragma once

#include <algorithm>
#include <cmath>

#include "bodycourse.h"
#include "calibrate.h"
#include "director.h"
#include "rng.h"
#include "tube.h"
#include "vibwheel.h"
#include "maqam.h"

namespace pajupilli {

class SoundingSet;  // (src/band.h)

// A player's vibrato: the wheel of vibwheel.h with a person's body. A rotating complex number z
// (a phasor), turned each block by its angle, an amplitude loop holding |z| at 1; its real part
// is the lung pressure's pulse (the abdomen and the throat). Being a rotation, not a sine of a
// phase, its speed can wander without a jump:
//   - Breathing: the speed (~15 %) and the depth (~20 %) wander, each a noise
//     through two low-passes: the speed's 0.15 s (~1 Hz: it drifts within a
//     few pulses, never within one), the depth's 0.6 s (~0.3 Hz); scaled by
//     the player's wander.
//   - The breath: harder support (dynamics) swings a little faster.
//   - The onset, a random path per attack: none at first; after ~0.3 s the
//     depth comes in over ~0.4 s (a smoothstep to a random power); most notes
//     at their rate from the start, ~10 % starting slower (55-80 %).
// PJ_VIBNOISE scales the breathing. step(dt, rate, sinceOn, support, wander), env(), rateMul and
// depthMul are the wheel's.
class Vibrato : public VibWheel {
 public:
  void seed(unsigned s) { VibWheel::seed(familySeed((uint64_t(s) << 32) | 31337, Stream::kVibrato, s)); }
  void setPhase(double ph) { setAngleRad(ph); }
};

class Performer {
 public:
  explicit Performer(Tube& t);
  virtual ~Performer() = default;
  virtual void noteOn(int midi, int velocity) = 0;
  virtual void noteOff(int midi) = 0;
  virtual void render(float* out, int n) = 0;
  virtual void setHold(bool h) = 0;               // keep blowing after the keys are up
  // The sustain pedal as its controller moves (CC 64, 0..127; held from 64): a piano hears how
  // fast it moves (its dampers' landing), the rest only whether it is held.
  virtual void sustainPedal(int cc) { setHold(cc >= 64); }
  // The foot controller (CC 4, 0..1 as cc / 127): the hi-hat's pedal, 0 up (open) .. 1 down (closed), as the
  // e-drums send it (src/hihatinst.h). The rest do nothing with it.
  virtual void footController(double /*x*/) {}
  // (-play) A one-wind instrument whose keys' levels are their reeds' own voicing (the reed organ): the key's level
  // (gmKeyDb, dB) is given to it as that, and its velocity, the wind, is left the file's. The rest: false.
  virtual bool voicesKeys() const { return false; }
  virtual void voiceKey(int /*midi*/, double /*db*/) {}
  // Its own breath wander, and its own vibrato and flutter: rate, phase and
  // depth differ from player to player, so an ensemble never pulses together.
  virtual void seed(unsigned s) = 0;
  // One of many alike in a section (src/stringsect.cc): this player's own ways, fixed for its
  // seat (seat 1, 2, ...): how true it stops, its vibrato, its bow. A player alone is not varied.
  virtual void vary(unsigned /*seat*/) {}
  // (-play) How much the other parts are playing in this instrument's register just now (0:
  // nothing, ~1: a full texture). A soloist plays with more drama over less (the harmonica's hands).
  virtual void setAccompaniment(double /*busy*/) {}
  // (-play) What the other channels sound (src/band.h; `self`: this part's channel, left out),
  // read at the start of each block; and what this player tunes its key to now (cents against
  // equal temperament), written back into it (0: a fixed pitch). The fretless bass listens.
  virtual void setBand(const SoundingSet* /*band*/, int /*self*/) {}
  virtual double tuning(int /*key*/) const { return 0; }
  // (-play) The director's cue for the next key (director.h): its vector of intentions. Here
  // what every player can do with it: a harder or softer attack for the emphasis, the vibrato's
  // depth and speed. A player that can do more (the bow's own vibrato and its delay) adds that.
  // The level comes separately, block by block, as the breath (setBreath).
  // (-play) The next key's body velocity (a held part's, director.h Direction::bodyVel): its attack at the
  // key's velocity, the note's body at this one. A player whose velocity drives the whole note (the bow's
  // speed) lets it go to this after the attack; the others leave it to the voice's gain (src/ensemble.h).
  virtual void bodyNext(int velocity) { nextBody_ = velocity; }
  // (-play) The next key's body planned over its length (src/bodycourse.h, before its bodyNext): a player that
  // carries the body's course takes it with the body; the rest keep the body's one level.
  virtual void bodyCourseNext(const BodyCourse& c) { nextCourse_ = c; }
  // (-play) The next key a sforzando (the conductor's, src/sforzando.h; before its bodyNext): its accent let go to the
  // body after hold s with tau s, not PJ_VELBODY_HOLD's and the player's usual lag. A player that carries its body by
  // its own means (the air, src/windplayer.h) takes them; the rest leave it to the ensemble's gain.
  virtual void sforzandoNext(double hold, double tau) { nextSfzHold_ = hold, nextSfzTau_ = tau; }
  // (... a bowed sforzando under the file's ride: the next stroke bites, whatever its velocity; BowPlayer)
  virtual void sforzandoBite(double /*hard*/) {}
  virtual void direct(const Cue& c) {
    cue_ = c;
    cued_ = true;
    hardness_ = std::clamp(1.0 + 0.7 * c.v[kCueAccent], 0.6, 1.9);
    vibDepth_ = 0.05 * c.v[kCueVibDepth] * (inst_.design ? inst_.design->reed.vibScale : 1.0);
    vibRate_ = 5.0 * c.v[kCueVibRate];
    vibFrom_ = WheelBloom::heard(c.v[kCueVibDelay]);
  }
  // (live) An instrument's own use of the controller's knobs K1..K8 (k 0..7, x 0..1); true if it took
  // the knob (the Tonewheel's drawbars on K1-K4), false to leave it to the common map.
  virtual bool setKnob(int /*k*/, double /*x*/) { return false; }
  // The cents one unit of the lip roll bends (setLipRoll's 1: General MIDI's +-2 semitones for most);
  // 0: the wheel is not a pitch bend here (the lips, a wah, a bellows), a file's bend range unread.
  virtual double bendCents() const { return 200; }
  // Fixed input-gesture lookahead latency (s) that -play should compensate by advancing event times
  // (e.g. JazzGuitarPlayer's 8 ms chord-gathering window; 0 for zero-latency instruments).
  virtual double latency() const { return 0; }
  // A file's sound controllers (General MIDI 2: CC 71 the resonance, 72 the release time, 73 the
  // attack time, 74 the brightness; 64 the patch as it is): an instrument that has them takes them.
  virtual void soundController(int /*cc*/, int /*v*/) {}
  // The pizzicato switch (CC 80, General Purpose 5, on from 64: a button or footswitch held or latched; -seq
  // "pizz 1"): on a bowed string (violin, viola, cello, contrabass and their sections) every key from now on
  // plucked at once (x >= 0.5), or bowed again; a key keeps the way it began until it is let go. The rest
  // do nothing with it.
  virtual void setPizzicato(double /*x*/) {}
  virtual void setColLegno(double /*x*/) {}  // (a bowed string's col legno, CC 81: 0 off, 1 tratto, 2 battuto)
  // Brass muting / hand-stopping (CC 67 soft pedal or MusicXML con sord. / gestopft: 0 open .. 1 muted/stopped).
  virtual void setMute(double /*x*/) {}
  // (-play) The file's own ride of the level (its expression, CC 11, held notes' level moved in the file), dB against
  // the usual (expression 100), smoothed, block by block. A player that plays it (the bow: BowPlayer::setLevelRide) plays
  // its keys at that level and gives back its own change of level, so the fader's level stays the file's; the rest
  // leave it to the fader.
  virtual void setLevelRide(double /*db*/) {}
  // Before each block, one player at a time (the ensemble renders its players side by side after): what a player shows
  // the others of its section for the block to come (the bow's last change: BowPlayer, staggered bowing).
  virtual void blockStart() {}
  // A synthesizer's portamento (a file's CC 65 on, its rate CC 5; src/ensemble.h setPortamento): the next key
  // slides from `fromKey` at `secsPerOctave`, its control voltage's lag. The rest do nothing with it.
  virtual void portamento(int /*fromKey*/, double /*secsPerOctave*/) {}
  // The mod wheel (CC 1, 0 .. 1) as General MIDI means it, the vibrato: at the top the director's
  // deep vibrato (a cue of 2); the note takes the deeper of it and its own (vibOrWheel).
  void setModWheel(double x) { modWheel_ = std::clamp(x, 0.0, 1.0); }

  // A lead that projects into the room as a singer does (the owner, 2026-12-05: "make the saw-lead and similar like
  // singers who change their orientation slightly and project differently into the space they are in with
  // 'phrasing'"; src/performer.cc project): its model beams its highs (Tube::beamOn), and the player turns that beam
  // with the phrases. projectOn: from now on, its draws on `seed`; project: each block, after render, on its sound.
  void projectOn(uint64_t seed);
  void project(const float* out, int n);
  // (project's: a note being sung or played now, not its release; a player that keeps its note elsewhere says so)
  virtual bool projectSounding() const { return note_ >= 0 && blowing_; }
  void setDynamics(double d) { dyn_ = d; }      // 0 pp .. 1 ff (breath, lip opening)
  void setBreath(double b) { breathCtl_ = b; }   // added to dynamics (joystick, pad pressure)
  // A file's breath controller (CC 2, 0..1) as the whole of the level, for an instrument that has one
  // (the accordion's bellows); false: not this one's.
  virtual bool breathController(double) { return false; }
  void setPressureScale(double s) { pressScale_ = s; }  // multiplies the breath pressure (tests: -ramp)
  void setVibrato(double depth) { vibDepth_ = depth; }  // fraction of lung pressure
  void setVibratoRate(double hz) { vibRate_ = hz; }
  void setLipRoll(double r) { roll_ = r; }       // -1 .. 1: pitch bend with the lips
  void setNoise(double n) { noiseCtl_ = n; }     // breath noise multiplier
  void setAir(double a) { air_ = a; }            // 0 focused .. 1 airy
  void setWander(double w) { wander_ = w; }      // 0 machine-steady .. 1 natural .. 3 unsteady
  void setBrightness(double b) { brightness_ = b; }  // jet offset / reed opening
  void setFlutter(double depth) { flutter_ = depth; }  // 0 .. 1
  void setHardness(double h) { hardness_ = h; }  // attack: 0.5 soft .. 2 hard
  // The syllable a brass or reed player says into the instrument ("da", "ta", "te", "ti", "to",
  // "du"; "-": the player's own). The consonant is the tongue: -1 a soft "d" (a slower release,
  // the breath rising slower) .. 1 a hard "t". The vowel is the mouth, shaped by the tongue into
  // a resonance held through the note (Embouchure::tract): u 350, o 450, a 650, e 1100, i 1800 Hz.
  // Which of these colours a note carries at which dynamics: tools/colours.py.
  void setSyllable(double consonant, double vowelHz, double amount = 1) {
    sylHard_ = consonant;
    vowelHz_ = vowelHz;
    vowelAmt_ = vowelHz > 0 ? amount : 0;
  }
  bool setSyllable(const char* s) {
    double c = 0, hz = 0;
    for (; *s; ++s) {
      switch (*s) {
        case 'd': c = -1; break;
        case 't': c = 1; break;
        case 'u': hz = 350; break;
        case 'o': hz = 450; break;
        case 'a': hz = 650; break;
        case 'e': hz = 1100; break;
        case 'i': hz = 1800; break;
        case '-': break;
        default: return false;
      }
    }
    setSyllable(c, hz);
    return true;
  }
  void setRelease(double s) { release_ = s; }    // breath release time (s)
  void setFormantSpread(double s) { formantSpread_ = s; }  // synths: each key its own filter (0..1)

  // Per-note corrections from calibration. cover: the pitch control of the
  // lips (a flute: the uncovered width; a duct: the breath; a reed: the lip
  // force), at mezzo-forte, soft and loud; press: the breath; jet: the lip-to-edge
  // distance (flutes).
  double coverTrim[128], coverLoTrim[128], coverHiTrim[128], dynLo[128], dynHi[128], pressTrim[128], jetTrim[128];
  double jetSoftTrim[128] = {};  // (Calibration::jetSoft)
  double dampTrim[128];  // a reed: the lips' damping on it (Calibration::damp)
  float contactTrim[128];  // brass: the lips meeting when loud, x (Calibration::contact)
  float lip2Trim[128];  // brass: the inward lip mode falling when loud, x (Calibration::lip2)
  int fingering[128];  // the calibration's choice of fingering (brass)
  // An instrument's own note (NoteInfo::natural): its pitch with the lips at rest, cents off
  // the tempered one; the ear tunes it from there (a chord's correction on top), not to the
  // tempered pitch. 0 for every other note.
  double ownCents[128] = {};
  float startOff[128][Calibration::kOffs] = {}, earSlope[128][Calibration::kOffs] = {};
  float coverCurve[128][Calibration::kCurve] = {};  // (Calibration::curve)
  void setCalibration(const Calibration& c) {
    for (int i = 0; i < 128; ++i) {
      // (i is a sounding key, as noteInfo takes it: noteInfo holds it to the written lo .. hi itself. A test of i
      // against lo .. hi here was the written range on a sounding key, off by the transposition.)
      const NoteInfo* ni = inst_.design ? noteInfo(inst_, i) : nullptr;
      ownCents[i] = ni && ni->natural && c.ok[i] ? c.cents[i] : 0;
      coverTrim[i] = c.cover[i];
      coverLoTrim[i] = c.coverLo[i];
      coverHiTrim[i] = c.coverHi[i];
      dynLo[i] = c.dynLo[i];
      dynHi[i] = c.dynHi[i];
      pressTrim[i] = c.press[i];
      jetTrim[i] = c.jet[i];
      jetSoftTrim[i] = c.jetSoft[i];
      dampTrim[i] = c.damp[i];
      contactTrim[i] = c.contact[i];
      lip2Trim[i] = c.lip2[i];
      fingering[i] = c.fingering[i];
      for (int k = 0; k < Calibration::kOffs; ++k) { startOff[i][k] = c.off[i][k]; earSlope[i][k] = c.earSlope[i][k]; }
      for (int k = 0; k < Calibration::kCurve; ++k) coverCurve[i][k] = c.curve[i][k];
    }
  }
  int sounding() const { return note_; }
  // What the instrument's length should add (cents) so that the note stands in tune whatever its
  // lips and its ear do now (a reed: Calibration::off; Voice uses it in a maqam).
  virtual double pitchTrim() const { return 0; }
  double soundingAt() const { return note_ < 0 ? -1 : glideNote(); }  // (through a glide: between two keys)
  bool busy() const { return blowing_; }
  double vibrato() const { return vibDepth_; }
  // The mod wheel's vibrato depth (in vibDepth_'s units), and the deeper of it and the note's own.
  double wheelVib() const { return modWheel_ > 0 ? 0.1 * modWheel_ * (inst_.design ? inst_.design->reed.vibScale : 1.0) : 0.0; }
  double vibOrWheel() const { return modWheel_ > 0 ? std::max(vibDepth_, wheelVib()) : vibDepth_; }  // the vibrato knob's depth (setVibrato)
  // Play this note `cents` off its tempered pitch, tuned by ear with the lips.
  void setTuning(double cents) { ear_ = true; earCents_ = cents; }
  void setEar(bool on) { ear_ = on; }  // listen and tune held notes with the lips
  double earCorr() const { return earCorr_; }  // (what the ear has trimmed the lips by now: log)
  const NoteInfo* info(int midi) const { return noteInfo(inst_, midi); }
  // The fingering the player uses: the calibration's choice.
  const NoteInfo* played(int midi) const {
    const NoteInfo* a = noteInfo(inst_, midi, fingering[midi & 127]);
    return a ? a : info(midi);
  }
  const Instrument& instrument() const { return inst_; }
  // The last note-on's articulation (Performer::articulate), by name.
  const char* articulation() const {
    static const char* const kNames[] = {"slur", "glide", "tongued legato", "du", "tu", "breath", "accent"};
    static_assert(sizeof(kNames) / sizeof(kNames[0]) == kArtAccent + 1, "a name for every Articulation");
    return lastArt_ >= 0 && lastArt_ <= kArtAccent ? kNames[lastArt_] : "?";
  }

 protected:
  int nextBody_ = 0;  // (bodyNext: for the next key; 0: its own velocity)
  BodyCourse nextCourse_;  // (bodyCourseNext: for the next key)
  double nextSfzHold_ = -1, nextSfzTau_ = -1;  // (sforzandoNext: for the next key; -1: none)
  Cue cue_{};         // the director's last cue (cued_: there was one)
  bool cued_ = false;
  // The cue's vibrato delay (s into the note; 0: none given, the player's own onset): for the
  // players that have a vibrato wheel to give it to (winds, brass, synth leads).
  double vibFrom_ = 0;
  // The pitch of the note from a band-pass around it: each upward zero
  // crossing gives one period; corr (log of the pitch control) follows the
  // error (dcents / dcorr = `slope`) with time constant tau (s), after `clock`
  // seconds on the note.
  // Errors within +-dead cents are let be.
  // Errors beyond +-range cents are another regime, not a matter for the lips: ignored.
  void listen(const float* x, int m, double& corr, double cents, double clock, double slope, double tau,
              double dead = 0, double range = 1e9);
  double heard_ = 0;  // the last error the ear measured (cents), 0 before
  // The lips' (the cover trim's) setting for the note at dynamics dyn, between
  // the calibrated soft, mezzo-forte and loud settings (log).
  double coverAt(int note, double dyn) const;
  bool lipCurve_ = false;  // (the calibration's lip curve followed, as PJ_BRASS_LIPCURVE: lipcontact.h brassFF)

  // How a new note starts, decided at its key with no look-ahead
  // (research/playing_techniques.md 5.1), from the overlap with the key
  // before, the gap since the last release, the key's hardness and how it
  // compares with the key before:
  //   - overlap, a similar velocity: a slur (the fingers only);
  //   - overlap, a much harder key (or a very hard one): tongued legato, a
  //     light "du" on the moving air;
  //   - overlap, a much softer key pressed very softly (velocity <= 45: a
  //     deliberate touch, not legato's ordinary spread): a portamento, the fingers sliding off
  //     and onto the holes (keys, valves half-way) while the lips follow,
  //     over ~60 ms + 25 ms per semitone, longer the softer the key; only
  //     where the fingering lets the pitch glide (not a pan flute's pipes,
  //     not a jet's register change on one fingering);
  //   - no overlap, inside the release or a gap under 80 ms: "du" (a hard
  //     key: "tu");
  //   - from silence: a breath attack, "tu" or an accent by velocity.
  enum Articulation { kArtSlur, kArtGlide, kArtTongueLegato, kArtDu, kArtTu, kArtBreath, kArtAccent };
  // Call at the note-on before note_ changes; overlap: a key still held (or the pedal).
  Articulation articulate(int midi, int velocity, bool overlap);
  Articulation decide(int midi, int velocity, bool overlap);
  // Call at the last key's release (no key left, no pedal): a short note
  // (held under ~120 ms) ends with the tongue (staccato), a longer one with the breath.
  void released();
  // Each block.
  void tick(double dt) { now_ += dt; glideT_ += dt; stopClock_ += dt; }
  bool gliding() const { return glideFrom_ >= 0 && glideT_ < glideDur_; }
  // Progress of the glide, 0 .. 1 (smooth).
  double glideMix() const;
  // The pitch the glide passes (fractional MIDI note) and its frequency.
  double glideNote() const { return gliding() ? glideFrom_ + (note_ - glideFrom_) * glideMix() : note_; }
  double glideFrequency() const { return inst_.droneLo >= 0 ? tunedHz(glideNote()) : blownHz(glideNote()); }
  // The lips' setting along the glide: the old note's, moving to the new one's (x this).
  double glideCover(int note, double dyn) const;
  // The fingers' glide for the next fingering (signed s: + rising), once.
  double takeHoleGlide() { const double g = holeGlide_; holeGlide_ = 0; return g; }
  void cancelGlide() { glideFrom_ = -1; holeGlide_ = 0; }
  // The ear during a glide: it stops listening; its correction on the old
  // note fades out along the glide (dropped at once, it jolts the lips).
  void glideEar() {
    earClock_ = 0;
    earCorr_ = glideEar_ * (1 - glideMix());
  }
  // The tongue's stop at a staccato release: multiplies the tongue's opening.
  double tongueStop() const { return stopping_ ? std::max(0.0, 1 - stopClock_ / 0.004) : 1; }

  // (projectOn: the pose's state; projected: what the room last heard of it)
  bool project_ = false;
  Rng projRng_{streamSeed(Stream::kLeadProject)};
  double projSideTo_ = 0, projDown_[2] = {0.09, 0.09}, projSideS_[2] = {0, 0}, projDrift_ = 0;
  double projPosed_[2] = {-1, -1}, projRest_ = 1e9, projOn_ = 0, projEnding_ = 0;  // (projEnding_: s since the phrase's end was cued)
  int projNote_ = -1;
  Tube& tube_;
  const Instrument& inst_;
  double fs_;
  int note_ = -1;
  bool blowing_ = false, hold_ = false;
  double pressScale_ = 1;
  double dyn_ = 0.5, breathCtl_ = 0, vibDepth_ = 0.0, vibRate_ = 5.0, roll_ = 0;
  double modWheel_ = 0;  // (setModWheel)
  double sylHard_ = 0, vowelHz_ = 0, vowelAmt_ = 0;  // (setSyllable)
  double noiseCtl_ = 1, brightness_ = 1, air_ = 0.35, wander_ = 1;
  double flutter_ = 0, hardness_ = 1, release_ = 0.030, formantSpread_ = 0;
  bool ear_ = false;
  double earCents_ = 0, earCorr_ = 0, earClock_ = 0;
  double bp1_ = 0, bp2_ = 0, lastCross_ = -1, prevBp_ = 0;
  // Articulation.
  double now_ = 0, lastOnAt_ = -1e9, lastOffAt_ = -1e9, lastVel_ = 64;
  int glideFrom_ = -1;
  double glideCurve_ = 1;  // (a zahfa: > 1 lingers by the note it leaves, < 1 lets go early)
  double glideT_ = 1e9, glideDur_ = 0, holeGlide_ = 0, glideEar_ = 0;
  // (a pan flute's glide: a run over the pipes between, src/player.cc; the note it left, -1: none asked)
  int runFrom_ = -1;
  bool stopping_ = false;
  int lastArt_ = 0;
  double stopClock_ = 1e9;
  double kRetongue_, kDvTongue_, kDvGlide_, kGlideVel_, kGlide_, kStaccato_, kDetache_;
};

}  // namespace pajupilli
