// A player of one instrument: turns keys into fingerings, breath, tongue and
// lips. Written for the flutist (player.h) and the reed player (reedplayer.h), who share these
// controls, the calibration trims and the ear; by now the common base of every instrument's player
// (drums, pianos, strings, choirs, effects: Voice::makePlayer in voice.cc has the roster). What belongs here:
// whatever the voice, the ensemble or -play sends a player without knowing which it is, as a virtual that does nothing
// for those it does not concern (a bow's, a pedal's, a wind's); and what most players share. What only one player's own
// code calls belongs in that player.
#pragma once

#include <memory>
#include <algorithm>
#include <cmath>
#include <cstdint>

#include "lapsway.h"
#include "bodycourse.h"
#include "calibrate.h"
#include "director.h"
#include "instrument.h"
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
  // (gmKeyDb, dB) is given to it as that, and its velocity, the wind, is left the file's; likewise the players that pull or
  // strike each key by its level (the double bass, the finger and pick basses, the guitars, the layered reversed cymbal). The
  // rest: false. Asked only where velocityAsGain (src/instruments.cc) does not already give the level as a gain.
  virtual bool voicesKeys() const { return false; }
  virtual void voiceKey(int /*midi*/, double /*db*/) {}
  // Unremapped file velocity for the next noteOn (used by multi-layer players like reverse-cymbal
  // whose timbre blend tracks written velocity while level uses velocityRemap).
  virtual void rawVelocity(int /*vel*/) {}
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
  // (the set is borrowed: it outlives the player, or is set to nullptr, no band, before it goes)
  virtual void setBand(const SoundingSet* /*band*/, int /*self*/) {}
  virtual double tuning(int /*key*/) const { return 0; }
  // (-play) The next key's body velocity (a held part's, director.h Direction::bodyVel): its attack at the
  // key's velocity, the note's body at this one. A player whose velocity drives the whole note (the bow's
  // speed) lets it go to this after the attack; the others leave it to the voice's gain (src/ensemble.h).
  virtual void bodyNext(int velocity) { nextBody_ = velocity; }
  // Force the next overlapping noteOn to take kArtGlide without overwriting lastVel_/velDynTarget_
  // (used by brass-section pitch-bend semitone steps instead of encoding glide via magic velocity 30).
  // (secs, curve: the glide's own time and its shape, over 1 slower at first; 0: by its interval)
  void forceGlideNext(double secs = 0, double curve = 1) { nextGlide_ = true, nextSecs_ = secs, nextCurve_ = curve; }
  // (-play) The next key's body planned over its length (src/bodycourse.h, before its bodyNext): a player that
  // carries the body's course takes it with the body; the rest keep the body's one level.
  virtual void bodyCourseNext(const BodyCourse& c) { nextCourse_ = c; }
  // (-play) The next key a sforzando (the conductor's, src/sforzando.h; before its bodyNext): its accent let go to the
  // body after hold s with tau s, not PJ_VELBODY_HOLD's and the player's usual lag. A player that carries its body by
  // its own means (the air, src/windplayer.h) takes them; the rest leave it to the ensemble's gain.
  virtual void sforzandoNext(double hold, double tau) { nextSfzHold_ = hold, nextSfzTau_ = tau; }
  // (... a bowed sforzando under the file's ride: the next stroke bites, whatever its velocity; BowPlayer)
  virtual void sforzandoBite(double /*hard*/) {}
  // (-play) The director's cue for the next key (director.h): its vector of intentions. Here
  // what every player can do with it: a harder or softer attack for the emphasis, the vibrato's
  // depth and speed. A player that can do more (the bow's own vibrato and its delay) adds that.
  // The level comes separately, block by block, as the breath (setBreath).
  // (It sets what setHardness, setVibrato and setVibratoRate set, and what it set stands until the next: -play cues every
  // note, and no one uses both.)
  virtual void direct(const Cue& c) {
    cue_ = c;
    cued_ = true;
    ++cueSeq_;
    hardness_ = std::clamp(1.0 + 0.7 * c.v[kCueAccent], 0.6, 1.9);
    vibDepth_ = 0.05 * c.v[kCueVibDepth] * (inst_.design ? inst_.design->reed.vibScale : 1.0);
    vibRate_ = vibBase_ * c.v[kCueVibRate];
    vibFrom_ = WheelBloom::heard(c.v[kCueVibDelay]);
  }
  void clearCue() { cue_ = Cue{}; cued_ = false; }
  bool cued() const { return cued_; }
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
  virtual void soundController(int /*cc*/, double /*v: 0 .. 127*/) {}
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
  // A bass sounds under this part: 0 none .. 1 (the held synths give it their low end: src/lead.cc).
  virtual void setBassUnder(double /*share*/) {}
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
  // reach (m): the player's place moves with the turning too, this far to a side at the most usual turn (0: turns only).
  void projectOn(std::uint64_t seed, double reach = 0);
  // An acoustic guitar or a banjo moving in its player's lap (src/lapsway.h): its model beams its highs from its top
  // (Tube::beamOn first), project() moves it by its own sound. swaying: where it is now, or null.
  void swayOn(LapSway::Kind k, std::uint64_t seed) { moveWith(std::make_unique<LapSway>(k, seed), kLapRest); }
  // ... any other so (src/movers.h); rest: its axis below the horizontal at rest (radians), as beamOn's reference.
  void moveWith(std::unique_ptr<Mover> m, double rest) { lap_ = std::move(m), lapSet_ = {}, lapRest_ = rest; }
  const LapPose* swaying() const { return lap_ ? &lap_->pose() : nullptr; }
  static constexpr double kLapRest = -8 * 3.14159265358979 / 180;  // (the top leaned back a little: its axis over the horizontal)
  void project(const float* out, int n);
  // (-out_mp4: where a player so turned faces now, radians: below the horizontal, to a side; false: not turned)
  bool facing(double* down, double* side) const { *down = projDown_[1], *side = projSideS_[1]; return project_; }
  // (project's: a note being sung or played now, not its release; a player that keeps its note elsewhere says so)
  virtual bool projectSounding() const { return note_ >= 0 && blowing_; }
  void setDynamics(double d) { if (std::isfinite(d)) dyn_ = d; }      // 0 pp .. 1 ff (breath, lip opening)
  void setBreath(double b) { if (std::isfinite(b)) breathCtl_ = b; }   // added to dynamics (joystick, pad pressure)
  // A file's breath controller (CC 2, 0..1) as the whole of the level, for an instrument that has one
  // (the accordion's bellows); false: not this one's.
  virtual bool breathController(double) { return false; }
  void setPressureScale(double s) { if (std::isfinite(s)) pressScale_ = s; }  // multiplies the breath pressure (tests: -ramp)
  void setVibrato(double depth) { if (std::isfinite(depth)) vibDepth_ = depth; }  // fraction of lung pressure
  void setVibratoRate(double hz) { if (std::isfinite(hz)) vibRate_ = hz; }
  void setLipRoll(double r) { if (std::isfinite(r)) roll_ = r; }       // -1 .. 1: pitch bend with the lips
  // The wheel (roll_) as a released note hears it: a break of more than 40 cents after its key is up (the file recentres the
  // wheel, or bends ahead for the next note) is not its own, and it rings on at the bend it had; a wheel moved along the
  // release it follows. Called once a block. PJ_TAIL_BEND=0: every tail breaks with the wheel, as before 2026-12-30.
  double tailRoll(bool keyDown) {
    static const bool kOn = knob("PJ_TAIL_BEND", 1) > 0;
    if (keyDown || !kOn) tailCut_ = false;
    else if (std::fabs(roll_ - tailRoll_) * (bendCents() > 0 ? bendCents() : 200) > 40) tailCut_ = true;
    if (!tailCut_) tailRoll_ = roll_;
    return tailRoll_;
  }
  void setNoise(double n) { if (std::isfinite(n)) noiseCtl_ = n; }     // breath noise multiplier
  void setAir(double a) { if (std::isfinite(a)) air_ = a; }            // 0 focused .. 1 airy
  void setWander(double w) { if (std::isfinite(w)) { wander_ = w; straight_ = w <= 0; } }  // (0: a measured tone, also without the flutes' natural vibrato; PJ_WANDER=0 leaves that)  // 0 machine-steady .. 1 natural .. 3 unsteady
  double wander() const { return wander_; }
  void setStraight(bool s) { straight_ = s; }
  bool straight() const { return straight_; }
  void setBrightness(double b) { if (std::isfinite(b)) brightness_ = b; }  // jet offset / reed opening
  void setFlutter(double depth) { if (std::isfinite(depth)) flutter_ = depth; }  // 0 .. 1
  void setHardness(double h) { if (std::isfinite(h)) hardness_ = h; }  // attack: 0.5 soft .. 2 hard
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
    if (!s || !*s) return false;  // (nothing said: "-" is the way back to the player's own)
    if (s[0] == '-' && s[1] == '\0') {
      setSyllable(0, 0);
      return true;
    }
    double c = 0, hz = 0;
    const char* p = s;
    if (*p == 'd') { c = -1; ++p; }
    else if (*p == 't') { c = 1; ++p; }
    switch (*p) {
      case 'u': hz = 350; ++p; break;
      case 'o': hz = 450; ++p; break;
      case 'a': hz = 650; ++p; break;
      case 'e': hz = 1100; ++p; break;
      case 'i': hz = 1800; ++p; break;
      case '\0': break;
      default: return false;
    }
    if (*p != '\0') return false;
    setSyllable(c, hz);
    return true;
  }
  void setRelease(double s) { if (std::isfinite(s) && s > 0) release_ = s; }    // breath release time (s)
  void setFormantSpread(double s) { if (std::isfinite(s)) formantSpread_ = s; }  // synths: each key its own filter (0..1)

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
  // earSlope: pitch sensitivity of embouchure control (`dcents / dcorr`, cents per log-control unit);
  // finite and non-zero for calibrated notes (0 safely disables ear correction in listen()).
  float startOff[128][Calibration::kOffs] = {}, earSlope[128][Calibration::kOffs] = {};
  float coverCurve[128][Calibration::kCurve] = {};  // (Calibration::curve)
  void setCalibration(const Calibration& c) {
    auto posOr = [](double v, double def) { return std::isfinite(v) && v > 0 ? v : def; };
    auto finOr = [](double v, double def) { return std::isfinite(v) ? v : def; };
    auto notNegOr = [](double v, double def) { return std::isfinite(v) && v >= 0 ? v : def; };
    for (int i = 0; i < 128; ++i) {
      // (i is a sounding key, as noteInfo takes it: noteInfo holds it to the written lo .. hi itself. A test of i
      // against lo .. hi here was the written range on a sounding key, off by the transposition.)
      const NoteInfo* ni = inst_.design ? noteInfo(inst_, i) : nullptr;
      ownCents[i] = ni && ni->natural && c.ok[i] && std::isfinite(c.cents[i]) ? c.cents[i] : 0;
      coverTrim[i] = posOr(c.cover[i], 1.0);
      coverLoTrim[i] = posOr(c.coverLo[i], 1.0);
      coverHiTrim[i] = posOr(c.coverHi[i], 1.0);
      dynLo[i] = std::clamp(finOr(c.dynLo[i], 0.15), 0.0, 1.0);
      dynHi[i] = std::clamp(finOr(c.dynHi[i], 1.0), 0.0, 1.0);
      pressTrim[i] = posOr(c.press[i], 1.0);
      jetTrim[i] = posOr(c.jet[i], 1.0);
      jetSoftTrim[i] = finOr(c.jetSoft[i], 0.0);
      dampTrim[i] = posOr(c.damp[i], 1.0);
      // (0 is a setting here, not a missing value: the walk reached further without it. Taken for 1, 2026-12-22, the trumpet
      // played 30 .. 45 c sharp on lips it had not learned.)
      contactTrim[i] = float(notNegOr(c.contact[i], 1.0));
      lip2Trim[i] = float(notNegOr(c.lip2[i], 1.0));
      fingering[i] = c.fingering[i];
      for (int k = 0; k < Calibration::kOffs; ++k) {
        startOff[i][k] = float(finOr(c.off[i][k], 0.0));
        earSlope[i][k] = float(finOr(c.earSlope[i][k], 0.0));
      }
      for (int k = 0; k < Calibration::kCurve; ++k)
        coverCurve[i][k] = std::isfinite(c.curve[i][k]) && c.curve[i][k] > 0 ? c.curve[i][k] : 0.0f;
    }
  }
  int sounding() const { return note_; }
  // What the instrument's length should add (cents) so that the note stands in tune whatever its
  // lips and its ear do now (a reed: Calibration::off; Voice uses it in a maqam).
  // (only a voice resampled for its notes, Voice::bend_: a maqam, or a concert pitch off 440. At 440 in equal temperament
  // the model is heard as it is, the lips' and the ear's tuning alone, and this is not asked.)
  virtual double pitchTrim() const { return 0; }
  // (Voice: the model's sound is played back x r for the note now; 0: not resampled. For what must not move with it, a drone)
  void resampled(double r) { resampled_ = r; }
  // The gain the ensemble gives the block to come (its key's velocity and level, src/ensemble.cc): a sound of the
  // voice's that is not the note's, the duduk's drone, is given back what it takes.
  void outputGain(double g) { outGain_ = g; }
  double soundingAt() const { return note_ < 0 ? -1 : glideNote(); }  // (through a glide: between two keys)
  bool busy() const { return blowing_; }
  double vibrato() const { return vibDepth_; }
  // The mod wheel's vibrato depth (in vibDepth_'s units), and the deeper of it and the note's own.
  double wheelVib() const { return modWheel_ > 0 ? 0.1 * modWheel_ * (inst_.design ? inst_.design->reed.vibScale : 1.0) : 0.0; }
  double vibOrWheel() const { return modWheel_ > 0 ? std::max(vibDepth_, wheelVib()) : vibDepth_; }  // the vibrato knob's depth (setVibrato)
  // Play `cents` off the tempered pitch, tuned by ear with the lips: from now until it is called again (0: tempered). The
  // ear goes on with it, a player's that had none too (the bagpipe's: src/reedplayer.cc) and over PJ_REEDEAR=0.
  void setTuning(double cents) { ear_ = true; if (std::isfinite(cents)) earCents_ = cents; }
  void setTuningCents(double cents) { if (std::isfinite(cents)) earCents_ = cents; }  // (without altering ear_)
  void setEar(bool on) { ear_ = on; if (!on) heardAge_ = 1e9; }  // listen and tune held notes with the lips
  bool ear() const { return ear_; }
  double earCorr() const { return earCorr_; }  // (what the ear has trimmed the lips by now: log)
  const NoteInfo* info(int midi) const { return noteInfo(inst_, midi); }
  // The fingering the player uses: the calibration's choice.
  const NoteInfo* played(int midi) const {
    const NoteInfo* a = noteInfo(inst_, midi, fingering[midi & 127]);
    return a ? a : info(midi);
  }
  const Instrument& instrument() const { return inst_; }
  // The last note-on's articulation (Performer::articulate), by name: the common decision. A player may start the note
  // otherwise (the shakuhachi's breath, a whistle's cut, a slur it could not practise: src/player.cc, reedplayer.cc).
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
  // error (`slope` = dcents / dcorr, must be finite and non-zero; `tau` > 0 s)
  // where `clock` is elapsed seconds on the current note at the end of this block
  // (crossing times <= 20 ms are blanked; `clock * fs_ <= m` resets filter & crossing state).
  // Errors within +-dead cents are let be.
  // Errors beyond +-range cents are another regime, not a matter for the lips: ignored (neither corr nor heard_/heardAge_ updated).
  void listen(const float* x, int m, double& corr, double cents, double clock, double slope, double tau,
              double dead = 0, double range = 1e9);
  double heard_ = 0;  // the last error the ear measured (cents), 0 before
  // ... and how long ago (s). A pitch over a fourth off the note's is not taken (another register), and heard_ stays.
  double heardAge_ = 1e9;
  bool heardNow() const { return note_ >= 0 && heardAge_ < 0.002 + 4 / noteFrequency(note_); }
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
  //     where the fingering lets the pitch glide (a pan flute runs over its pipes instead;
  //     not a jet's register change on one fingering); a director's slide (kCueSlide, src/zahfa.h) at any velocity,
  //     before the tongued legato where the pitch can glide;
  //   - no overlap, inside the release or a gap under 80 ms: "du" (a hard
  //     key: "tu");
  //   - from silence: a breath attack, "tu" or an accent by velocity.
  // The same key again while it sounds (held by the pedal) is tongued: there is no interval to slur. No glide, a
  // director's slide included, over more than kGlideSpan semitones, from the key before or from the pitch sounding: an
  // octave, as far as one register's holes reach. The hard key's, the accent's and the "tu"'s limits are divided by
  // hardness_ (a cue's accent raises it), the breath's by hardness_ where that is over 1 (breathBelow).
  enum Articulation { kArtSlur, kArtGlide, kArtTongueLegato, kArtDu, kArtTu, kArtBreath, kArtAccent };
  // Call at the note-on before note_ changes; overlap: a key still held (or the pedal).
  Articulation articulate(int midi, int velocity, bool overlap);
  Articulation decide(int midi, int velocity, bool overlap);
  static constexpr int kGlideSpan = 12;
  // The velocity under which a note from silence starts on the breath alone (a harder attack lowers it).
  double breathBelow() const { return 35 / std::max(1.0, hardness_); }
  // Call at the last key's release (no key left, no pedal): a short note
  // (held under ~120 ms) ends with the tongue (staccato), a longer one with the breath.
  // ago: how long before now the key was let go (a player that waited before it stopped: Player::cutWait_).
  void released(double ago = 0);
  // Each block.
  void tick(double dt) { now_ += dt; glideT_ += dt; stopClock_ += dt; heardAge_ += dt; }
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
    heardAge_ = 1e9;
    earCorr_ = glideEar_ * (1 - glideMix());
  }
  // The ear begun anew (a new note, or what it heard turned NaN): listen()'s band-pass and
  // crossing state back to rest, and nothing heard yet on this note. The correction itself
  // is the caller's (it is not dropped here: that would jolt the lips, as in glideEar()).
  void resetEar() {
    bp1_ = bp2_ = prevBp_ = 0;
    lastCross_ = -1;
    heardAge_ = 1e9;
  }
  // The tongue's stop at a staccato release: multiplies the tongue's opening.
  double tongueStop() const { return stopping_ ? std::max(0.0, 1 - stopClock_ / 0.004) : 1; }

  std::unique_ptr<Mover> lap_;
  double lapRest_ = kLapRest, projReach_ = 0;
  LapPose lapSet_;  // (as last given to the model)
  // (projectOn: the pose's state)
  bool project_ = false;
  Rng projRng_{streamSeed(Stream::kLeadProject)};
  std::uint64_t projSeed_ = 0;  // (projectOn's, for PJ_PROJECT_LOG: the part and the player in it)
  unsigned cueSeq_ = 0, projCueSeq_ = 0;
  double projSideTo_ = 0, projDown_[2] = {0.09, 0.09}, projSideS_[2] = {0, 0}, projDrift_ = 0;
  double projPosed_[2] = {-1, -1}, projRest_ = 1e9, projEnding_ = 0;  // (projEnding_: s since the phrase's end was cued)
  int projNote_ = -1;
  double projOnAt_ = -1e9;  // (the key last posed for: lastOnAt_)
  Tube& tube_;
  const Instrument& inst_;
  double fs_;
  int note_ = -1;
  bool blowing_ = false, hold_ = false;
  bool tailCut_ = false;  // (tailRoll: the wheel broke away from the released note)
  double tailRoll_ = 0;
  double pressScale_ = 1;
  double dyn_ = 0.5, breathCtl_ = 0, vibDepth_ = 0.0, vibRate_ = 5.0, roll_ = 0;
  double vibBase_ = 5.0;  // (the instrument's own vibrato rate, Hz, that a cue's rate multiplies: the duduk's 4.1)
  double modWheel_ = 0;  // (setModWheel)
  double sylHard_ = 0, vowelHz_ = 0, vowelAmt_ = 0;  // (setSyllable)
  double noiseCtl_ = 1, brightness_ = 1, air_ = 0.35, wander_ = 1;
  bool straight_ = false;  // (setWander(0): a steady tone to measure)
  double flutter_ = 0, hardness_ = 1, release_ = 0.030, formantSpread_ = 0;
  bool ear_ = false;
  double resampled_ = 0;  // (resampled())
  double outGain_ = 1;    // (outputGain())
  double earCents_ = 0, earCorr_ = 0, earClock_ = 0;
  double bp1_ = 0, bp2_ = 0, lastCross_ = -1, prevBp_ = 0;
  // Articulation.
  double now_ = 0, lastOnAt_ = -1e9, lastOffAt_ = -1e9, lastVel_ = 64;
  double glideFrom_ = -1;  // (a key, or between two: a glide begun in another)
  double glideCurve_ = 1;  // (a zahfa: > 1 lingers by the note it leaves, < 1 lets go early)
  double glideT_ = 1e9, glideDur_ = 0, holeGlide_ = 0, glideEar_ = 0;
  bool nextGlide_ = false;
  double nextSecs_ = 0, nextCurve_ = 1;  // (forceGlideNext's)
  // (a pan flute's glide: a run over the pipes between, src/player.cc; the note it left, -1: none asked)
  int runFrom_ = -1;
  bool stopping_ = false;
  int lastArt_ = -1;  // (none decided yet)
  double stopClock_ = 1e9;
  double kRetongue_, kDvTongue_, kDvGlide_, kGlideVel_, kGlide_, kStaccato_, kDetache_;
};

}  // namespace pajupilli
