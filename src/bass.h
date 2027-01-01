// A plucked double bass (research/double_bass.md): four strings, the fingers,
// a bridge, the strings behind it and the tailpiece, and the body
// (bassbody.h).
//
// Each string: its 64 lowest modes in each of two directions (y: away from
// the top plate; z: along it, the way the finger pulls), each a displacement
// and a velocity (4 x 64 float32s). Every mode sits at its own frequency (a
// stiff string's overtones run a little sharp) with its own decay.
//   - All four end on the same bridge: the bridge's acceleration drives every
//     string's modes, so the strings not played ring along.
//   - A hard pluck stretches the string: its tension rises with its
//     amplitude, so the pitch starts a little sharp and falls.
//   - The fingerboard lies under the string: where a strong pluck swings it
//     down onto the board, the board pushes back (the growl, the slap).
//   - A stopped string ends on a fingertip: more loss, more so high up.
//
// Behind the bridge each string goes on to the tailpiece (a short length,
// 6 modes, away from the top only), and the tailpiece, a mass on its cord,
// swings on them.
//
// The bridge: a mass on its legs. Its top moves against the feet up and down
// (stiff) and sideways on its waist (softer: the bridge's own resonance,
// which passes the strings' overtones under it and holds them back above
// it). Sideways force rocks the feet: one down, the other up. Each string
// sits at its own notch: the low strings press the bass foot more.
//
// The fingers: a jazz bassist plucks with two, the index and the middle,
// taking turns (or both together for an accent). Each is a pad of some width
// that pulls the string aside (mostly along the top), holds, and lets it slip
// off. Their skin is calloused, tougher than an ordinary fingertip: the pad
// gives less, so the string leaves it faster and cleaner (a slip of about a
// millisecond: more of the upper overtones), and it damps the string less
// while it holds. The middle finger is longer and stronger: it plucks a
// little further from the bridge and a little deeper; the index is lighter.
// A finger landing on a string that still sounds stops it first.
//
// The colour is alive, never one fixed spectrum dying away:
//   - The two directions are not alike. Across the top the string's ends
//     give differently than towards it, so every overtone has two slightly
//     different pitches (up to 0.3 % apart, each overtone its own), and the
//     plane of its swing turns slowly. Heard through the bridge, each
//     overtone swells and fades at its own slow rate.
//   - A gut string is not uniform: each overtone a few cents off its place
//     and with its own damping (up to +-25 %).
//
// PJ_BASS_SYMP, _AFTER, _TAIL, _BRIDGE, _TMOD, _BOARD = 0 switch a part off
// (to hear what it does); PJ_BASS_ALIVE scales the aliveness (0: none).
#pragma once

#include <cstdio>
#include <cstdint>

#include "bassbody.h"
#include "bodybank.h"
#include "knob.h"
#include "rng.h"

namespace pajupilli {

struct BassString {
  double f0;       // open frequency (Hz)
  double length;   // m
  double tension;  // N
  double stiff;    // inharmonicity B: f_k = k f0 sqrt(1 + B k^2)
  double loss0, loss1;  // decay rates (1/s): loss0 + loss1 k^1.2
  double ea;       // the string's stretch stiffness E A (N)
  double action;   // its height over the fingerboard's end (m)
  // Its twist (the bow's torsional modes, PJ_BOW_TWIST_MODES): the torsional waves' speed against the transverse's, and
  // their Q (0: the defaults, PJ_TORS_RATIO 5.2 and PJ_TORS_Q 40; research/cello.md 1.1).
  double torsRatio = 0, torsQ = 0;
};

// An instrument of this construction: the double bass, or the cello (research/cello.md), the
// same parts at its size.
struct BassSpec {
  BassString strings[4];     // low to high
  int open[4];               // their open notes (MIDI)
  int top;                   // the top of the stopped notes (above: harmonics)
  double notch;              // the strings' spacing on the bridge (m)
  double crown;              // the bow's angle from one string to the next (rad)
  double bridgeM;            // the bridge's top, above the waist (kg)
  double bridgeFy, bridgeQy; // its top against the feet, up and down (Hz, 1 / Q)
  double bridgeFz, bridgeQz; // ... sideways on the waist: the bridge's own resonance
  double tailM, tailF, tailQ;  // the tailpiece on its cord (kg, Hz, Q)
  double bridgeKx, bridgeCx, cordK, cordC;  // along the strings (N/m, N s/m)
  double bridgeH, feet;      // bridge height, foot spacing (m)
  double afterLen;           // bridge to tailpiece (m)
  double boardEnd;           // the fingerboard's end to the bridge (m)
  double hair;               // the bow hair's width on the string (m)
  double bodyRate, bodyStiff, bodyAir;  // the body's losses (BassBody::setDamping)
  const BodyData* body;
  // What is heard: the levels that bring the far sound, the f-hole, the bridge pickup and the
  // top by the bridge to a like level, and the two sides' difference.
  double farLevel, holeLevel, pickupLevel, topLevel;
  double bowLength;          // the hair's length used in a stroke (m)
  double vibRate;            // the vibrato's speed x the knob's (a bassist's is slower)
  const float* bowLevels;    // each bowed note against its neighbours (dB; tools/bowlevels.py), from bowLevelLo
  int bowLevelLo, bowLevelN;
  double bowSpeed;           // the bow's speed at ff less its 5 cm/s at pp (m/s)
  double vibNat;             // the player's own vibrato on a stopped note under the bow, with no knob
                             // (cents each way in the first position; wider up the neck: the same
                             // finger travel on a shorter string)
  // The endpin on the stage floor: the bridge's force on the body, as far as the pin passes it,
  // sets the floor going around its own resonance (Hz, Q); floorGain: its sound against the
  // body's far sound (0: none).
  double floorGain, floorF, floorQ;
  // The open strings below equal temperament (semitones): a cello is tuned in pure fifths down
  // from its A (C 5.9, G 3.9, D 2.0 cents flat), so its open strings' overtones meet and do not
  // beat; the stopping finger makes up the difference.
  double openFlat[4];
  double pizzWait;           // (s) a key let go within this is plucked; keys sound this much late (0: none)
  double muteM;              // the mute's mass on the bridge's top (kg; con sordino)
  double attackScale = 1;    // the stroke's ease-in against the bass's (a light string speaks sooner)
  double bowWmax = 0.5;      // the bow drives the modes turning up to about this much a sample (rad;
                             // 0.5: 3.8 kHz at 48 kHz), the higher ones less and less
  // (Viola.md, findings 1 to 3.) The strings, the bow and the bridge are stepped this many times
  // a sample (the body once, with the feet's mean force): at one step a sample the bowed string
  // had not converged (the same note at twice the rate played 6 to 9 cents sharper, its overtones
  // up to 10 dB otherwise), and the bow could not be let drive a high note's upper modes. bowWmax
  // stays what it is at 48 kHz (a frequency: x 7.6 kHz).
  int oversample = 1;
  // The bow's force sharpens the string's corner as it passes under the hair: the bow drives the
  // modes up to bowWmax x (its force against the force of a forte stroke, 40 cm/s at the same
  // place) to this power (0: always bowWmax; 0.75: pp 0.3 x, mf 0.76 x, f and above 1.1 x), no
  // further than a step can follow (0.5 rad a step). Louder is brighter, as under a real bow.
  double bowBright = 0;
  // The body above its grid (src/bodybank.h): the level of a bank of resonances from about 1 kHz
  // up, against the far sound (0: none).
  double bankGain = 0;
  // The bow's place by how loud (BowPlayer: near the bridge and flat at ff, far and tilted at pp)
  // and its wandering: 1 on, 0 the place as before (1.12 - 0.3 x the velocity, held).
  double bowReach = 0;
  // The bank's band (Hz): its resonances from bankLo to bankHi, one per bankStep, its level falling
  // faster above bankCorner (src/bodybank.h). The viola's: where its grid stops holding (26 mm
  // between masses), a resonance per 80 Hz. A smaller body has them higher and fewer: each by
  // its size (the plates' modal density goes with their area).
  double bankLo = 900, bankHi = 9000, bankStep = 80, bankCorner = 4500;
  // The rosin's flicker (PJ_BOW_NOISE) in what decides the string's release and catch: the grip's
  // limit and the slipping speed (1: the whole flicker, as in the friction; 0: none of it, only
  // the friction while slipping flickers, the hiss). Under a cello's C or G string, sticking 10 to
  // 15 ms a period, a grip flickering at ~2.7 kHz let go mid-stick at a soft bow: the string slipped
  // twice a period (weaknesses.md 2.2).
  double gripFlicker = 1;
  // The player's ear for the surface sound (BowPlayer): heard slipping twice a period, it leans
  // into the string (up to this much of the window, Bass::bowForce's pressure); heard crushed,
  // it eases. 0: no ear.
  double slipEar = 0;
  // The bow's hair across its width in bands (Bass::bandContact, PJ_BOW_BANDS overrides): 1 the one contact.
  int bowBands = 1;
  // The bowed set chosen by ear (research/bow_width.md 14; PJ_BOW_NEW): the hair in bands, the double stops' set (the
  // strings' pushes through the bridge, the whole hair between them, one string's slip dipping the other's grip), the
  // ears. 0 as before.
  int bowNew = 0;
  // With bowReach: how far the hair tilts at pp (1 the violin's: all the way, only its far 40 % touching).
  double bowTiltMax = 1;
  // With bowReach: its wandering from stroke to stroke, x PJ_BOW_WANDER (the viola's about half: at the violin's, its open
  // C's fundamental dipped 3 dB 540 ms of 5 s against 380 without, the test's bow turns).
  double bowWander = 1;
};
extern const BassSpec kDoubleBassSpec, kCelloSpec, kViolaSpec, kViolinSpec, kFiddleSpec, kKontraSpec;
// The plucked jazz double bass's gut strings from their gauges and the material (src/bass.cc); the
// bowed contrabass keeps the spec's.
const BassString (&jazzGutStrings())[4];
// Modern post-1970 steel-core rope-wound double bass strings (Spirocore Mittel / Belcanto medium,
// 106 cm scale: tighter, lower damping for > 2 s E1 sustain and open upper partials; src/bass.cc).
const BassString (&steelBassStrings())[4];
// A Baroque player's gut strings for the violin, the viola or the cello (src/bass.cc baroqueGutStrings): plain gut for
// the upper ones, silver wound on gut below, from their gauges at A 440. nullptr: no such set for this spec.
const BassString* baroqueGutStrings(const BassSpec& sp);

class Bass {
 public:
  ~Bass();  // (its snapped resonances' pitches given back: bankSnap)
  Bass(const Bass&) = delete;  // (bankSnap's register knows it by its address)
  Bass& operator=(const Bass&) = delete;
  static constexpr int kStrings = 4, kModes = 64, kAfter = 6, kBoard = 5, kTwModes = 16;
  explicit Bass(double fs, const BassSpec& spec = kDoubleBassSpec);
  const BassSpec& spec() const { return spec_; }
  void setStringDef(int s, const BassString& def);
  // Strings the spec does not carry (the plucked double bass's own gut set, jazzGutStrings()):
  // each set as the constructor sets the spec's. stopStiff: a stopped string's stiffness grows as
  // the square of its shortening (B ~ 1 / l^2) and the hand stops it where its fundamental, not a
  // length, is in tune.
  void restring(const BassString* strings, bool stopStiff);
  // Pluck string s, stopped at a sounding length (m; 0: open): pull depth (m),
  // where (share of the sounding length from the bridge), the pull's angle
  // from the top's plane (rad; outward positive: the string then swings back
  // onto the fingerboard). finger: 0 index tip, 1 middle tip, 2 the jazz pull
  // (the two as one), 3 the thumb, 4 the flat finger (the index's side along
  // the string), 5 the nail, -1: the tips take turns. pad: the finger's contact along the string
  // (m; 0: the finger's own width, as a jazz bassist's), for a smaller instrument's fingertip.
  // release: a fleshy fingertip letting go (s, its time constant: the force falls as (1 + t / release)
  // e^(-t / release), smooth, no edge, most of the rasp gone); 0: the skin's slide and edge, as before.
  // (Strings stepped more than once a sample: the modes above ~19 kHz are not plucked, tapered off
  // to nothing at 24 kHz, so that nothing above the output's band reaches the body's mean.)
  void pluck(int s, double stoppedLength, double depth, double where = 0.2, double angle = 0.3, int finger = -1,
             double pad = 0, double release = 0, double edgeScale = 1.0, double padScale = 1.0);
  // The left hand moves on a sounding string: a new length over `glide` s
  // (a slide; short: a hammer-on or pull-off), without a pluck.
  void setLength(int s, double stoppedLength, double glide);
  // The left hand's own little blow or pluck as it comes down on the string or leaves it (a hammer-on, a pull-off): pulled
  // `depth` (m) aside `from` (m) from the stopped end, and let go; what the string sounds goes on.
  // soft: a fingertip stopping at a slide's end, flesh alone.
  void tap(int s, double depth, double from, double angle, bool soft = false);
  // A harmonic (flageolet): a finger lies lightly on the string at 1/n of its
  // sounding length for a moment after the pluck: every overtone that moves
  // there dies under it, and the n-th and its multiples ring on. Call after
  // pluck().
  void touch(int s, int n, double secs = 0.09, double rate = 900);
  // Pluck string s on the wrong side of the bridge, between it and the
  // tailpiece: a short, high ping (the string's 6th overtone), whatever the
  // left hand does.
  void pluckBehind(int s, double depth);
  // The bow on string s (arco): its speed along its stroke (m/s; the sign is
  // the stroke's direction: down-bow positive), the force pressing it on the
  // string (N; 0: it leaves the string), where (m from the bridge), and how
  // fast speed and force get there (s; riseForce: the force's own time, if
  // not the speed's). Call again whenever they change.
  //   The hair grips the string by its rosin: while they move together the
  // string sticks to it (friction up to 0.9 x the force); pulled off, it
  // slips back under a weaker friction that falls with the slipping speed
  // (0.35 x at high speed), until it is caught again: once a period, the
  // string's kink running round (Helmholtz's motion). Solved every sample
  // with the string's own answer to the force (Friedlander's construction,
  // with its hysteresis: a sticking string sticks while it can, a slipping
  // one slips while it can: so a heavy bow plays flat, then crushes the
  // note; a light fast one whistles on the surface). Each string is bowed
  // along the bridge's crown at its notch: the outer strings partly towards
  // the top.
  void bow(int s, double speed, double force, double where, double rise = 0.02, double riseForce = 0);
  // The next stroke on string s lands (PJ_BOW_LAND; the owner, 2026-12-06: "the violin teacher shows that the bow should
  // 'land' on the string like an airplane when a new note is started, I hear our string instruments having a bit more
  // brutal start"): the speed and the weight come in together, each in two stages (an S, no corner at the touch), the
  // weight's of 0.41 x lead x t, the speed's of 0.41 x t, the speed from `arrive` x its own; their ratio stays in
  // Schelleng's window all the way (the bow drawn before its weight, arrive 0.5, whistled 100-300 ms longer).
  // The next stroke on string s bites (the owner's paste, 2026-12-06, on martele, colle and fouette): the bow pressed
  // at rest, `press` x the stroke's weight, for `pinch` s (the hair biting into the string: no sound), then pulled to
  // `kick` x the stroke's speed in `acc` s; the string held by the static friction until it breaks free (the bite's
  // click: the stored pull let go as one corner), then the weight let go to the stroke's in `rel` s ("pronation must
  // release instantaneously at the moment of breakaway") and the speed back to the stroke's over `decay` s. pinch 0:
  // thrown (fouette): the weight there at the touch, let go at once, the bow already fast.
  // On a string the bow is on already, it bites at once: pinch > 0 stops the bow there and pinches anew (a staccato in
  // one bow, a hooked stroke), pinch 0 is an impulse inside the stroke (the speed kicked, the weight x press let go in
  // rel: a Viotti's accent); the weight goes on from where it is.
  // (The pull starts from the speed the bow has: nothing after a pinch, the running stroke's or the throw's without one.
  // From nothing always, the pull's least time (PJ_BITE_ACC_MIN) had a Viotti's accent stop the bow in its slur.
  // PJ_BITE_RUNNING 0: as before)
  static bool kBiteRunning();
  void biteNext(int s, double press, double pinch, double kick, double acc, double rel, double decay) {
    Str& t = str_[s];
    t.nBite = true, t.nBiteP = float(press), t.nBiteTp = float(pinch), t.nBiteK = float(kick), t.nBiteAcc = float(acc);
    t.nBiteRel = float(rel), t.nBiteDecay = float(decay);
    if (t.bowOn) {
      t.nBite = false, t.landing = t.bouncing = false, t.landT = 0;
      t.biting = true, t.biteFree = pinch <= 0, t.biteClock = 0;
      t.biteP = float(press), t.biteTp = float(pinch), t.biteK = float(kick), t.biteAcc = float(acc), t.biteRel = float(rel), t.biteDecay = float(decay);
      t.biteV0 = pinch <= 0 && kBiteRunning() ? t.bowV : 0.0f;
      if (pinch <= 0) t.bowF = t.bowFm = t.bowF * float(press);
    }
  }
  // Bounce on string s from now (the owner's paste of 2026-12-07 on the strokes: spiccato, "the bow drops onto the
  // string from a small height and rebounds after each note"; sautille, "a very rapid, involuntary bounce in the middle
  // of the bow"): the hair on the string as one half sine of the contact force, `peak` x the stroke's weight over `on`
  // s (about half the bow's bounce period there, bounceHz), then off it (`floor` x the weight: 0 off, a little: the
  // hair brushing it) until the next note bounces again; the bow at the stroke's speed throughout. The rigid bow's
  // bounce: the stick's own motion is not solved, its contact force is drawn (stage 2's throwBow solves it).
  void bounce(int s, double peak, double on, double floor) {
    Str& t = str_[s];
    t.bouncing = true, t.bouncePk = float(peak), t.bounceOn = float(std::max(0.004, on)), t.bounceFloor = float(floor), t.bounceClock = 0;
    t.landT = 0, t.nBite = false, t.biting = t.landing = false;
  }
  void unbounce(int s) { str_[s].bouncing = false; }
  void landNext(int s, double t, double arrive) { str_[s].landT = float(t), str_[s].landArrive = float(arrive); }
  // The hair's tilt, 0 .. 1 (before bow()): flat (0), all of the ribbon on the string, pressed
  // evenly: a loud stroke near the bridge; tilted (1), the stick leaning towards the fingerboard,
  // only its far 40 % touching, pressed hardest at its edge furthest from the bridge: pianissimo,
  // a flute-like tone far from the bridge.
  void setBowTilt(int s, double tilt) { str_[s].bowTilt = float(std::clamp(tilt, 0.0, 1.0)); }
  // String s shares the bow's hair with the other strings so marked (a double stop: BowPlayer).
  // The hair is not rigid along the stroke: between the frog and the tip it is a spring (a ribbon of
  // ~160 horsehairs, 2.8e-6 m2 on a violin bow, E ~6 GPa, two segments of half its length: 1.1e5
  // N/m), with its own mass (a third of the ribbon's, 0.7 g: ~2 kHz, the hair's longitudinal
  // resonance, c / 2L) and losses (Q ~5); each string's friction pushes it back, and the other
  // strings under the same hair feel that as the hair's speed changing under them: the two notes'
  // stick-slip cycles pull at each other (Pitteroff & Woodhouse 1998, the hair's compliance). Each
  // string feels the others' pushes only: its own were in the single string's measured behaviour all
  // along. PJ_BOW_HAIR (1; 0: the hair rigid), PJ_BOW_HAIR_Q (5). (With the elastic bow, PJ_BOW_ELASTIC, one
  // hair of its own modes under all the strings, each feeling its own push too, replaces this spring.)
  void shareBow(int s, bool on) {
    bowShared_[s] = on;
    if (!on) hairU_[s] = hairV_[s] = 0;
  }
  // The elastic bow (PJ_BOW_ELASTIC; Bass::Bass explains it): where the strings touch the hair along
  // its length, m from the frog's end of the hair (BowPlayer, as the stroke moves; never called: the
  // hair's middle). The hair gives along the stroke and across it the more, the nearer its middle;
  // the stick weighs the more on the string, the nearer the frog.
  void setBowAt(double fromFrog);
  double bowAt() const { return bowAt_; }
  double hairLength() const { return hairLen_; }
  double hairWidth() const { return kHair; }
  double strokeLength() const { return bowLen_; }  // (the hair's length used in a stroke, m)
  // A Baroque bow in the hand (its size against the modern one's; bass.cc). Before the first note.
  void takeBaroqueBow();
  // (stage 2: the bow thrown at string s, spiccato: the stick lands so that the hair presses at most
  // about `peak` x the force the stroke asks (Bass::bow), the arm pressing `arm` x it meanwhile and
  // the hand easing (BowPlayer); once the hair is off the string again, the hand holds it off)
  void throwBow(int s, double peak, double arm);
  bool elasticAcross() const { return elastic_ >= 2; }
  // (stage 2: the bow's own bounce on string s where it now touches it (Hz): the stick's mass at the
  // contact on the hair's, the stick's and the string's give in series; Askenfelt & Guettler 1998)
  double bounceHz(int s) const;
  float bowNormal(int s) const { return nN_[s]; }  // the hair's force on the string now (N; tests)
  bool bowOffString(int s) const { return nOff_[s]; }  // (stage 2: the hair in the air over it)
  // The force for that speed and place: pressure 0 (the least that holds the
  // note) .. 1 (the most the string bears).
  // (harmonic n: the string swings in n parts, each as a string of its own.)
  double bowForce(int s, double speed, double where, double pressure, int harmonic = 1) const;
  // The left hand alone: string s stopped at this length (0: open), at once.
  void finger(int s, double stoppedLength);
  double length(int s) const { return str_[s].len; }
  // The left hand slides to the stop the string was just set to (setLength, finger) from `from` (m), over `glide` s:
  // a shift taken with the bow's change (BowPlayer's one string for a phrase).
  void slideFrom(int s, double from, double glide);
  // The violin family's low strings high up veiled (PJ_HIGH_LOSS: their losses by the overtones' own speed above the
  // 7th semitone; BowPlayer sets it). Others as built.
  void setHighVeil(bool on) { highVeil_ = on; }
  bool bowing(int s) const { return str_[s].bowOn; }
  bool slipping(int s) const { return str_[s].bowOn && str_[s].slipping; }  // (tests)
  unsigned releases(int s) const { return str_[s].releases; }  // releases so far: Helmholtz's motion, one a period
  // BowPlayer's ear at the release: string s's fundamental as tuned now, stopped and bent (Hz); when its last release
  // from the hair was and the strings' clock now (s); its first n modes, both ways (y then z), each as its swing's
  // phasor (q w + i v: turning backwards at the mode's rate) and its tuned rate (rad/s); a finger on it (till the left
  // hand leaves it, damp).
  double tunedHz(int s) const { return str_[s].w[0][0] / (2 * M_PI); }
  double releaseAt(int s) const { return double(str_[s].relStep) * dt_; }
  double stepClock() const { return double(steps_) * dt_; }
  void modes(int s, int n, float* re, float* im, float* w) const {
    const Str& t = str_[s];
    for (int d = 0; d < 2; ++d)
      for (int i = 0; i < n; ++i) re[d * n + i] = t.q[d][i] * t.w[d][i], im[d * n + i] = t.v[d][i], w[d * n + i] = t.w[d][i];
  }
  bool stopped(int s) const { return str_[s].stopped; }
  // The finger's damping of a string let go (damp): its amplitude's decay rate (1/s), 0 while it is not damped.
  double damping(int s) const { return str_[s].damping ? str_[s].dampRate : 0.0; }
  // The stopping finger pressed less (0: as stopped, firm; up to 0.9: as light as it still stops the string,
  // PJ_RELEASE_LHEASE): that share of its flesh's part of the stopped string's losses let go (tune). Retunes the string
  // when it changes.
  void setFingerEase(int s, double ease);
  void bend(int s, double cents);           // vibrato: the fingertip rocks
  // The string's peg (or its fine tuner): the open string this many cents off its own tuning, its harmonics with it (a
  // stopped note is where the finger puts it). 0, unless an orchestra tunes (src/tuneup.h): set again each block.
  void setPeg(int s, double cents) { str_[s].peg = cents; if (!str_[s].stopped) bend(s, 0); }
  // The left hand lies on the string: it dies at `rate` (1/s; a firm stop ~70,
  // a light touch ~10 lets it ring out).
  void damp(int s, double rate = 40);
  // A light thump of the hand on the top, by the bridge: a soft push of `force` (N), `secs` long.
  void thump(double force, double secs = 0.007) { thumpF_ = force; thumpLen_ = secs; thumpT_ = 0; }
  // (tests, Tube::testClick: an impulse sideways on the bridge's top, at its centre, in the next step)
  void click(double impulse) { click_ += float(impulse); rest_ = false; calm_ = 0; }
  // The mute (con sordino): its mass on the bridge's top, which lowers the bridge's own
  // resonances and holds the upper overtones back from the body (veiled, softer).
  void setMute(bool on) { kBridgeM = float(spec_.bridgeM + (on ? spec_.muteM : 0.0)); }
  void setSkin(double toughness) { skin_ = toughness; }  // 0 soft fingertip .. 1 calloused
  // One of a section's instruments (seat 1, 2, ...): its own build, as instruments of one
  // design differ (17 recorded violins: their levels per third of an octave 4 to 5 dB apart,
  // standard deviation, recording and player included): the plates up to 12 % stiffer or softer
  // (the wood resonances up to 6 % off), the air 8 %, the losses 25 % and the bridge's mass
  // 8 %, its upper resonances its own (BodyBank), and where it is heard from.
  void vary(unsigned seat);
  // Restore the authentic 410 mm built viola body (A0 ~225 Hz, B1 ~356/427 Hz; OrchestraReview Violin/Viola #6).
  void restoreBuiltViola() {
    body_.setVariation(1.0, 1.0);
    idealPlate_ = idealAir_ = 1.0;
  }
  int bowBands() const { return nBand_; }  // (the bow's bands across its ribbon: 1, the one contact)
  bool bowNew() const { return bowNew_; }  // (the bands' set, BassSpec::bowNew: off on a section's seat)
  // (the player's ear for the surface sound, BassSpec::slipEar: under 0 by the bands, 1.2 with them, none with one contact)
  double slipEar() const { return spec_.slipEar >= 0 ? spec_.slipEar : nBand_ > 1 ? 1.2 : 0; }
  // Another player's instrument of the same kind (Voice::seed): its own rosin and hair.
  void seed(unsigned s) {
    voice_ = s;  // (the overtones' characters: a solo instrument but the first its own, Stream::kBowOvertoneVoice)
    rng_.reseed(streamSeed(Stream::kBowNoise, s));
    fhRng_.reseed(streamSeed(Stream::kFholeTurb, s));
    if (nBand_ > 1) seedBands(s);
    // (the body's modes' own lobes, drawn by the voice: BassBody::setLobes; PJ_BODY_LOBES the strength G, 0: none;
    // 0.6 heard on the Sarabande and a quartet, "with lobes sounds better", 2026-12-06)
    static const float kLobes = float(knob("PJ_BODY_LOBES", 0.6));
    if (kLobes > 0) {
      lobeMix();
      body_.setLobes(s, kLobes);
    }
    if (bank_.on() || bankKappa_ > 0) bankInit(s);  // (the upper resonances by the voice: Stream::kBodyBankVoice)
    if (twistScale_ > 0) twistInit(s);  // (the twisting modes by the voice: Stream::kBodyTwist)
  }
  void lobeMix() { body_.setLobeMix(micFar_ / farLevel_, micHole_ / holeLevel_, micPickup_ / pickupLevel_, micTop_ / topLevel_); }
  // The strings' height over the fingerboard, x the instrument's (1): low (0.4)
  // and the strings graze the board (the growl); high (1.4): clean.
  void setAction(double scale);
  // The microphones' shares: far away, close to an f-hole, a bridge pickup.
  void setMics(double far, double fhole, double pickup) {
    micFar_ = float(far); micHole_ = float(fhole); micPickup_ = float(pickup);
    if (body_.lobesWanted()) lobeMix();
  }
  float sample(float testForce = 0);
  float side() const { return side_; }
  // The body's sound along its three axes (BassBody::dipole), on the far sound's scale.
  // Parts 3 .. 7 (dipoleParts() 8): the body's modes' second-order lobes; 0 .. 2 take their first order too
  // (BassBody::setLobes, PJ_BODY_LOBES), on the scale of the microphones' mix they are shares of (setLobeMix).
  float dipole(int k) const {
    if (rest_ || bodyOut()) return 0.0f;  // (PJ_BODY_OUT: no body sound, src/knob.h)
    const float lobe = body_.lobesWanted() ? body_.lobe(k) : 0.0f;
    return k < 3 ? dipScale_ * (body_.dipole(k) + bankG_ * bank_.dipole(k)) / farLevel_ + lobe : lobe;
  }
  int dipoleParts() const { return body_.lobesWanted() ? 8 : 3; }
  float footForce() const { return footForce_; }  // the bridge's bass foot on the top (N)  // left = sample + side, right = sample - side
  void reset();  // everything at rest (after a NaN)
  BassBody& body() { return body_; }
  double openLength(int s) const { return str_[s].def.length; }

 private:
  struct Str {
    BassString def{};
    double len = 1, lenFrom = 1, lenTo = 1, glideT = 1e9, glideDur = 0, bendCents = 0, peg = 0;
    bool stopped = false, damping = false, active = false, boardOn = false;
    alignas(64) float q[2][kModes] = {}, v[2][kModes] = {};
    // [direction]: the two directions differ a little in every mode.
    alignas(64) float cs[2][kModes], sn[2][kModes], w[2][kModes], wdt[2][kModes], decay[2][kModes];
    // (decay / w kept apart: the step's q takes g / w[i], a division a mode; with it kept, a multiply)
    alignas(64) float dw[2][kModes];
    alignas(64) float touch[kModes];  // a touching finger's damping of each mode, per sample
    double touchClock = 1e9, touchDur = 0;
    int touchN = 1;
    alignas(64) float turn[kModes];  // the plane of each mode's swing turns (rad per sample)
    alignas(64) float bridgeIn[kModes], slope[kModes], finger[kModes], stretch[kModes];
    alignas(64) float board[kBoard][kModes];
    float clear[kBoard] = {};
    float invModalMass = 0, notch = 0;
    // The bow: each mode's shape under the hair, their squares' sum, the
    // bridge's motion as seen there; speed, force (and where they are going).
    alignas(64) float bowShape[kModes] = {};
    float bowSum = 0, bowBr = 0, bowV = 0, bowF = 0, bowVTo = 0, bowFTo = 0, bowK = 0.01f, bowKF = 0.01f, bowSin = 0, bowCos = 1;
    float bowNoise = 0, bowTors = 0, bowTw = 0, bowTwR = 0;
    // (the twist's own modes under the hair, PJ_BOW_TWIST_MODES: surface displacement and velocity, each step's rotation
    // and decay, their shapes at the bow; their one-step admittance tY, the rest of bowTors a resistance tRes; tN live)
    alignas(64) float tq[kTwModes] = {}, tv[kTwModes] = {}, tcs[kTwModes] = {}, tsn[kTwModes] = {}, tdec[kTwModes] = {},
                      tw[kTwModes] = {}, tsh[kTwModes] = {};
    float tInvM = 0, tY = 0, tRes = 0, tR = 0;  // (tR: the spring's rate with the modes, for bowTwR)
    int tN = 0;
    float bowTilt = 0, bowTiltAt = 0;   // the hair's tilt (Bass::setBowTilt), now and as the shape was made
    float bowBright = 1, bowBrightAt = 1;  // the bow's reach against bowWmax now; as the shape was made
    float bowTurn = 0;  // (a change of direction under way: the speed it came from)
    float bowVm = 0, bowK2 = 0;  // (the paintbrush turn, PJ_ARCO_BRUSH: the arm's speed the hand's trails; its rate)
    // (the landing, landNext: the weight in two stages from nothing, bowFm the first; bowKL their rate; landing while
    // it settles; landT / landArrive what the next start asks)
    float bowFm = 0, bowKL = 0, bowKLV = 0, landT = 0, landArrive = 0, landClock = 0, landDur = 0;
    bool landing = false;
    // (the bite, biteNext: pinch (the weight x biteP at rest for biteTp), the kick (to biteK x the speed in biteAcc),
    // the weight let go to the stroke's in biteRel once the string breaks free, the speed back in biteDecay)
    float biteV0 = 0;  // (the bow's speed as the pull begins)
    float biteP = 0, biteTp = 0, biteK = 1, biteAcc = 0, biteRel = 0, biteDecay = 0, biteClock = 0;
    float nBiteP = 0, nBiteTp = 0, nBiteK = 1, nBiteAcc = 0, nBiteRel = 0, nBiteDecay = 0;
    bool biting = false, biteFree = false, nBite = false;
    // (the bounce, bounce(): the hair on the string as a half sine of bouncePk x the stroke's weight over bounceOn s,
    // then off by bounceFloor x it until the next; bounceClock from the touch)
    float bouncePk = 0, bounceOn = 0, bounceFloor = 0, bounceClock = 0;
    bool bouncing = false;
    double bowDist = 0;
    bool bowOn = false, slipping = true;
    unsigned releases = 0;  // the string's releases from the hair (stick to slip), counted on (BowPlayer's ear)
    double ease = 0;        // (the stopping finger's press eased: setFingerEase)
    uint64_t relStep = 0;   // (the step of the last release: releaseAt)
    double probeSlips = 0, probeF = 0, probeV = 0, probeD = 0, probeN = 0;  // (PJ_SLIP_PROBE: tools/test.py strings)
    // The finger: a force along its pull (N), rising, held, then slipping off.
    double fingerTarget = 0, fingerClock = 1e9, fingerAngle = 0.3, slip = 0.0012, cut = 0.00015, holdDamp = 12;
    double boardClock = 1e9, dampClock = 0, dampRate = 40, behindClock = 1e9;
    // Behind the bridge (y only).
    float aq[kAfter] = {}, av[kAfter] = {}, acs[kAfter], asn[kAfter], aw[kAfter], adecay[kAfter];
    float aInB[kAfter], aInT[kAfter], aSlopeB[kAfter], aSlopeT[kAfter];
    float aInvModalMass = 0;
  };
  void tune(Str& s);     // the modes' coefficients at the present length
  void bowShape(Str& s);
  // The twist's modes take the bow's force f for one step, then turn and decay (PJ_BOW_TWIST_MODES).
  static void twistStep(Str& s, float f, float dt) {
    const float k = dt * f * s.tInvM;
    for (int i = 0; i < s.tN; ++i) {
      const float v = s.tv[i] + k * s.tsh[i], x = s.tq[i] * s.tw[i];
      s.tq[i] = (x * s.tcs[i] + v * s.tsn[i]) * s.tdec[i] / s.tw[i];
      s.tv[i] = (s.tcs[i] * v - x * s.tsn[i]) * s.tdec[i];
    }
  }
  template <bool kHairs, bool kElastic, bool kDsHair = false>
  void stepStrings();    // one step of the strings, the bow, the tailpiece and the bridge
  void control();        // every 16 samples: slides, vibrato, which strings sound
  void setLowModes(const BassSpec& sp);
  void setBodyNl(const BassSpec& sp);
  void setFhole(const BassSpec& sp);  // (the f-holes' flow: its losses, turbulence and wings; PJ_FHOLE_*)
  void stepFhole();
  // The f-holes' flow (setFhole, an exploration; the grid's body only): the real holes' area against the
  // model's plug, the losses' and the turbulence's strengths, the turbulence's band (one-pole high- and
  // low-pass states per side), the wings (two a hole: a tapered cantilever each, its tip's displacement,
  // velocity, stiffness / mass, loss / mass, the volume it sweeps a metre of tip motion and its pressure's
  // force on the tip / mass) and their volume acceleration this sample.
  bool fhOn_ = false;
  float fhRatio_ = 1, fhLoss_ = 0, fhTurb_ = 0, fhHpA_ = 0, fhLpA_ = 0, fhNorm_ = 1;
  float fhHp_[2] = {}, fhHpIn_[2] = {}, fhLp_[2] = {};
  static constexpr int kChain = 6;  // (the turbulence's chain before a wing: PJ_FHOLE_CHAIN stages at most)
  struct Wing {
    float w2 = 0, d = 0, vol = 0, drive = 0, x = 0, v = 0;
    float cw = 0, cy[kChain] = {}, cv[kChain] = {};  // (the chain: w d, each stage's output and its rate)
    int side = 0;
  };
  int fhChain_ = 0;
  bool fhDirect_ = false;
  float fhChainAir_ = 1;  // (PJ_FHOLE_CHAIN_AIR: the chain's end on the holes' air too)
  Wing wing_[4];
  int nWing_ = 0;
  float wingAcc_ = 0;
  Rng fhRng_{streamSeed(Stream::kFholeTurb)};  // (each seat its own: vary)  // (the top under the feet as a nonlinear spring: PJ_CELLO_BODYNL_DB)
  float nlR_ = 0, nlFB_ = 0, nlFT_ = 0, nlInvB_ = 0, nlInvT_ = 0, nlQ_ = 1, nlC_ = 1;
  void stepLowModes(float force);
  const BassSpec& spec_;
  // (the instrument's constants, from its spec: named as when they were the bass's alone)
  float kBridgeM, kKy, kCy, kKz, kCz, kTailM, kTailK, kTailC, kBridgeKx, kBridgeCx, kCordK, kCordC;
  double kHair, kBridgeH_, kFeet_, kAfterLen_, kBoardEnd_;
  float farLevel_, holeLevel_, pickupLevel_, topLevel_;
  float floorG_ = 0, floorW_ = 0, floorD_ = 0, floorY_ = 0, floorV_ = 0, floorLp_ = 0;  // the stage floor under the endpin
  // The stage as a chain (PJ_CELLO_STAGE; setStage, stepStage): the endpin's contact, a riser's top in its modes,
  // the riser's air, the stage floor under it, each a resonance driven by the one before (its base moved), each
  // heard a little later than the body. In place of the one floor resonance above when on.
  struct StageRes { float w2 = 0, d = 0, g = 0, y = 0, v = 0; };
  static constexpr int kRiserModes = 5, kFloorModes = 3, kFloorTaps = 5;
  bool stageOn_ = false;
  float stageG_ = 0, stageGr_ = 0, stageGb_ = 0, stageGf_ = 0;
  StageRes pin_, riser_[kRiserModes], box_, floorM_[kFloorModes];
  std::vector<float> stageLine_;  // (the delays: riser, box, floor; a ring)
  int stageAt_ = 0, stageDr_ = 0, stageDb_ = 0, stageDf_[kFloorTaps] = {};
  void setStage(const BassSpec& sp);
  float stepStage(float feetY);
  // The instrument's weak low modes beside its body's (src/bass.cc setLowModes: the whole body and
  // the neck bending, PJ_CELLO_LOWMODES): each a resonance at the bridge, driven by the force down the
  // bridge's legs, its motion added to the feet's (the strings feel it, the microphones by the bridge
  // hear it); they move little volume and add nothing to the far sound of their own.
  struct LowMode {
    float w2 = 0, d = 0, invM = 0;  // (rad/s)^2, rad/s (w / Q), 1 / its mass at the bridge
    float x = 0, v = 0;
  };
  static constexpr int kLowModes = 3;
  LowMode low_[kLowModes];
  int nLow_ = 0;
  bool lowBowed_ = false;  // (driven under the bow too: PJ_CELLO_LOWMODES_BOWED)
  float lowY_ = 0, lowV_ = 0;  // their sum at the bridge: displacement, velocity
  double fs_, dt_;        // the strings' rate and step (the sample rate x oversample)
  double fsOut_, dtOut_;  // the sample rate: the body, what is heard
  int os_ = 1;
  float feetYSum_ = 0, footBSum_ = 0, footTSum_ = 0, srcSum_ = 0;  // (the steps of one sample, summed)
  float noiseK_ = 0.3f;
  double probeT_ = 0;  // (PJ_SLIP_PROBE: the strings' clock)
  float gripFlicker_ = 1;  // (BassSpec::gripFlicker)
  BassBody body_;
  BodyBank bank_;      // the body's upper resonances (BassSpec::bankGain)
  float bankG_ = 0;
  // The bank's band, its Q, and how strongly the bridge feels it (BodyBank::setFeel; PJ_BANK_FEEL x the design's kappa,
  // bankKappa_; 0: heard only). The cello and the double bass have one only when felt (their grids hold to ~400 /
  // ~250 Hz, their plates' modes denser: one per 35 / 18 Hz; heard x PJ_BANK_LOWGAIN, 0 until heard).
  double bankLo_ = 0, bankHi_ = 0, bankStep_ = 80, bankQ_ = 35, bankCorner_ = 4500, bankKappa_ = 0;
  void bankInit(uint32_t voice);
  void violaIdeal();  // (the viola's body as the others' are to their strings: PJ_VIOLA_IDEAL)
  double idealPlate_ = 1, idealAir_ = 1;
  void a0Tune();    // (A0 towards the piece's harmony: PJ_BODY_A0_TUNE)
  void bankSnap();  // (the felt bank's strongest resonances on the music's pitches: PJ_BANK_SNAP)
  // The top's twisting modes (PJ_BODY_TWIST, the scale of their admittance; 0: none; the owner, 2026-12-06: "whatever
  // is the twisting mode of the top plate should have the largest impact on the slippage"): the twist (the bouts
  // turning against each other) and CBR (the C-bouts shearing, the plates twisting against each other), which the
  // grid, its plates held at the ribs, cannot make. The bow's sideways pull rocks the bridge, its feet press by turns,
  // and these take it: driven by the feet's difference alone, moving them so (felt: the strings' bridge, the slip),
  // radiating next to nothing (the catalogue's "boring" radiators). Each player's within the design's ranges.
  BodyBank twist_;
  double twistScale_ = 0;
  void twistInit(uint32_t voice);
  // The feet's motion as the strings' bridge feels it: the body's, the bank's when felt, the twisting modes'.
  float footBW() const { return body_.bassFootW() + bank_.bassFootW() + twist_.bassFootW(); }
  float footTW() const { return body_.trebleFootW() + bank_.trebleFootW() + twist_.trebleFootW(); }
  float footBV() const { return body_.bassFootV() + bank_.bassFootV() + twist_.bassFootV(); }
  float footTV() const { return body_.trebleFootV() + bank_.trebleFootV() + twist_.trebleFootV(); }
  Str str_[kStrings];
  int ctl_ = 0;
  // The bridge's top (a mass on the legs) and the tailpiece.
  float uy_ = 0, vy_ = 0, uz_ = 0, vz_ = 0, ay_ = 0, az_ = 0;
  float ut_ = 0, vt_ = 0, at_ = 0;
  // Along the strings: the bridge's top tipping, the tailpiece on its cord.
  float ux_ = 0, vx_ = 0, xt_ = 0, vxt_ = 0, sumEAL_ = 0, sumEALa_ = 0;
  double action_ = 1;
  float prevVy_ = 0, prevVz_ = 0, footForce_ = 0, prevFootV_ = 0;
  double skin_ = 1;
  unsigned voice_ = 0;  // (seed: this render's voice number)
  unsigned seat_ = 0;  // (vary: a section's instrument; 0 the solo one)
  int nextFinger_ = 0;
  Rng rng_{streamSeed(Stream::kBowNoise)};  // (each seat its own: vary)
  bool rest_ = false;  // nothing sounds: not computed (Bass::sample)
  int calm_ = 0;       // samples of stillness so far
  float micFar_ = 0.25f, micHole_ = 0.42f, micPickup_ = 0.33f, micTop_ = 0.08f, width_ = 0.7f, side_ = 0;
  bool kSymp_, kAfter_, kTail_, kBridge_, kTmod_, kBoard_;
  uint64_t steps_ = 0;  // (the strings' steps so far: stepClock)
  float dipScale_ = 1;  // PJ_DIPOLE: the directional parts against the physical (1; 0: none)
  double thumpF_ = 0, thumpLen_ = 0.007, thumpT_ = 1e9;  // (s from its start)
  float click_ = 0;  // (Bass::click: N s, waiting for the next step)
  bool stopStiff_ = false;  // (restring)
  bool highVeil_ = false;  // (setHighVeil)
  double kAlive_ = 1;  // PJ_BASS_ALIVE: the two directions' differences and the string's irregularities
  static constexpr double kRise_ = 0.012, kHold_ = 0.003;
  // (a double stop's (Bass::shareBow): the hair along the stroke at a contact, its spring, losses
  // and mass; per string: shared, the hair's displacement and velocity there. Last, apart from Str:
  // the strings' arrays keep their places, a part without double stops computes as before.)
  float hairK_ = 0, hairC_ = 0, hairM_ = 1;
  bool bowShared_[kStrings] = {};
  float hairU_[kStrings] = {}, hairV_[kStrings] = {};
  // The elastic bow (PJ_BOW_ELASTIC). Stage 1: the hair's own modes along the stroke, one hair for
  // every string the bow touches: displacement, velocity, their rotation and decay a step, each
  // mode's shape at the contact; 2 / (the ribbon's mass); sum shape^2 x that (the hair's give at the
  // contact, a step's velocity per newton per second).
  static constexpr int kHairModes = 6;
  int elastic_ = 0;  // (0 off; 1 stage 1; 2 stages 1 and 2)
  double bowLen_ = 0.60, hairLen_ = 0.65, bowAt_ = -1;
  float hq_[kHairModes] = {}, hv_[kHairModes] = {}, hw_[kHairModes] = {}, hcs_[kHairModes] = {}, hsn_[kHairModes] = {};
  float hdec_[kHairModes] = {}, hsh_[kHairModes] = {};
  float hInvM_ = 0, hY_ = 0;
  // Stage 2: across the stroke, per string: the stick's place (m, towards the string from where the
  // hair just touches it at rest) and speed; the hair's force on the string; the arm's force and
  // the hand's damping; the hair's (and stick's) spring across and the stick's mass at the contact;
  // the hair off the string (bouncing).
  float nX_[kStrings] = {}, nV_[kStrings] = {}, nN_[kStrings] = {}, nArm_[kStrings] = {}, nHand_[kStrings] = {};
  bool nOff_[kStrings] = {}, nThrown_[kStrings] = {};
  float nYs_[kStrings] = {};   // (on the string: the string's place under the hair as the hand follows it, ~5 Hz)
  float nSlow_[kStrings] = {};  // (the hair's force across, through a 2 Hz low-pass: what the string is not pushed by)
  float nLine_[kStrings] = {};  // (PJ_BOW_ACROSS=2, the hair a line: the string's place re the hand, through the spring's low-pass)
  int nPhase_[kStrings] = {};   // (thrown: 1 flying in, 2 on the string, 3 off it again, the hand holding it)
  float nK_ = 0, nM_ = 0, nC_ = 0;  // (by the contact's place: setBowAt)
  double hairT_ = 60, bowMass_ = 0.06, bowBalance_ = 0.19, stickTip_ = 1150;
  // (PJ_SLIP_PROBE: the start, Guettler's criterion: s from the bow's landing to the first of five
  // periods each caught once, released within 10 % of a period of the last)
  double atkOn_[kStrings] = {}, atkLast_[kStrings] = {}, atkFirst_[kStrings] = {}, atkT_[kStrings] = {};
  int atkGood_[kStrings] = {};
  void hairSpring();
  void hairModes();  // (the hair's modes and the stick at the contact's place)
  // (stage 2: one step of the stick across the stroke at string si, the string moving vy, vz under
  // the hair; the hair's force on it)
  float normalForce(int si, const Str& s, float vy, float vz, float turnK, float dt);
  // A double stop's hair across its strings (shareBow; research/double_stops.md). The plane
  // (PJ_DS_PLANE): the hair lies on both strings, so each is bowed along their crown's chord, half
  // the crown's angle off its own stroke, gliding there in ~15 ms (dsAng_: each string's stroke
  // angle now; dsAng0_ its own). The normal force (PJ_DS_NORMAL): the hair between two neighbouring
  // strings is a short line under the hair's tension, a spring T / d (a violin's 60 N over 11 mm:
  // 5.5e3 N/m) between their places across the stroke: the string that rises into the hair takes
  // more of the arm's weight, its neighbour less (the sum the arm's), and the friction of each
  // follows; the push acts on the strings too. Its slow part (under ~5 Hz) is the arm's balance and
  // taken away (dsNSlow_). dsYp_: each string's place across the stroke under the hair, this step;
  // dsDN_: the force it adds.
  int dsPlane_ = 0;
  float dsNormal_ = 0, dsKd_ = 0;
  float dsAng_[kStrings] = {}, dsAng0_[kStrings] = {};
  float dsYp_[kStrings] = {}, dsNSlow_[kStrings] = {}, dsDN_[kStrings] = {};
  int dsShared_ = 0;  // (bowed strings under the shared hair now: control())
  void dsNormalForces(float dt);
  // The feet's contact (PJ_DS_IMD, dsFeet): kappa, a foot's static load (N), the strings bowed now;
  // each bowed string's pull through a copy of the bridge's top (displacement, velocity: y, z).
  float dsImd_ = 0, dsF0_ = 1;
  int dsBowed_ = 0;
  float shY_[kStrings] = {}, shVY_[kStrings] = {}, shZ_[kStrings] = {}, shVZ_[kStrings] = {};
  float dsSlowB_[kStrings] = {}, dsSlowT_[kStrings] = {}, dsSlowA_ = 0;  // (each string's slow load on each foot; its rate)
  bool dsSlowOn_[kStrings] = {};
  FILE* slipLog_ = nullptr;
  double slipClock_ = 0;
  float slipM_[kStrings] = {};
  // (PJ_DS_SLIPK, K: a double stop's strings feel the others' push on the bridge's top K times (1: as the bridge
  // gives it); K - 1, the copies' accelerations, each string's sum of the others')
  float slipK1_ = 0, shAY_[kStrings] = {}, shAZ_[kStrings] = {}, crossY_[kStrings] = {}, crossZ_[kStrings] = {};
  bool slipX_ = false;
  // A double stop's hair between its contacts (PJ_DS_HAIR, Bass::dsHairModes; research/double_stops.md 12): the
  // ribbon's hairs touching both strings as one longitudinal wave line from the frog (held) to the head (on the
  // stick's give along the hair), each bowed string at its own place along it (the strings' spacing apart); its
  // modes (displacement, velocity, rotation and decay a step, 1 / modal mass) and each string's shape at its
  // contact; each string's give at once (sum shape^2 / m). dsHairOn_: the line in the step (two strings bowed, or
  // still ringing after); dsHairX_: the contacts' place it was shaped for.
  static constexpr int kDsHairModes = 16;
  float dsHair_ = 0;
  int dsHairOn_ = 0;
  float dhq_[kDsHairModes] = {}, dhv_[kDsHairModes] = {}, dhw_[kDsHairModes] = {}, dhcs_[kDsHairModes] = {}, dhsn_[kDsHairModes] = {};
  float dhdec_[kDsHairModes] = {}, dhInvM_[kDsHairModes] = {}, dhsh_[kStrings][kDsHairModes] = {}, dhY_[kStrings] = {};
  double dsHairX_ = -1, dsHairTop_ = -1, dhEA_ = 0, dhRhoA_ = 0, dhStick_ = 0, dhQ_ = 10, dhGap_ = 0.011;
  void dsHairModes(int top);
  // The whole hair and bow in tension (PJ_DS_HAIR_CHAIN, with PJ_DS_HAIR; Bass::dcSetup, dcStep; research/double_stops.md
  // 13): the hairs touching both strings as a line of point masses from the frog (held by the hand) to the head, every
  // element carrying only its tension (the ribbon's pre-tension, uneven from hair to hair, plus its stretch; slack
  // instead of pushing: 1) or a plain spring (2, the comparison); the head on the stick's lowest bending modes. dcMode_
  // 0: the modal line above. Per node: displacement and velocity along the hair (m, m/s, towards the head); per
  // element: its tension's change from the pre-tension, and its slow part; the stick's modes; each string's contact
  // (m from the frog), the normal force's factor from the tensions beside it and the pull arriving at it.
  static constexpr int kDcMax = 192, kStickModes = 4;
  int dcMode_ = 0, dcN_ = 0, dcSub_ = 1, dcMirror_ = 0, stN_ = 0;
  float dcX_[kDcMax + 1] = {}, dcV_[kDcMax + 1] = {}, dcT_[kDcMax] = {}, dcTs_[kDcMax] = {}, dcTn_[kDcMax] = {};
  float dcDx_ = 0, dcM_ = 0, dcK_ = 0, dcT0_ = 60, dcDecay_ = 1, dcBeta_ = 0, dcY_ = 0, dcRel_ = 0, dcNormal_ = 0;
  float dcLpF_ = 0, dcLpS_ = 0, dcBowV_ = 0;
  float dcAt_[kStrings] = {}, dcNf_[kStrings] = {}, dcP_[kStrings] = {}, dcInF_[kStrings] = {}, dcInH_[kStrings] = {}, dcZ_ = 0;
  bool dcEarly_ = false;  // (this string's release now one the arriving pull brought: PJ_SLIP_LOG)
  float stQ_[kStickModes] = {}, stV_[kStickModes] = {}, stK_[kStickModes] = {}, stM_[kStickModes] = {}, stC_[kStickModes] = {};
  double bowAtFine_ = -1;  // (the contact's place along the hair, unrounded: setBowAt)
  unsigned dcTrig_[kStrings] = {};  // (releases the arriving pull let go early, counted: PJ_DS_HAIR_LOG)
  void dcSetup();
  void dcPlace(int top);
  float dcTension(float x) const;  // (the tension's change at x along the hair, N: between the elements' middles)
  void dcStep(const float* f, float dt);
  float dsFlickA_ = 1, dsFlickB_ = 0;  // (PJ_DS_FLICKER: one rosin under a double stop, the own and shared shares)
  // One string's slip lowers the other's grip (PJ_DS_SLIPXFER, k, 0 off; research/double_stops.md 14; the owner's
  // "magic friction factor", phenomenological): a bowed string's release in a double stop, its friction's drop d (N),
  // reaches each other bowed string after xferD_ s and lowers its static limit by k d (the pull's way per 13; the
  // other way x xferBack_), decaying with xferTau_ s, summed and clamped above the sliding friction. Or, with
  // PJ_DS_COSTART = margin > 0, only a co-start: at the arrival the string lets go at once if its grip is within
  // margin x k d of its limit, else nothing. Per string: the arrivals waiting (time, k d), the lowering at its time,
  // the last step's margin (m/s, + slipping) and friction (N); the releases it brought, counted.
  static constexpr int kXferQ = 16;
  float xferK_ = 0, xferBack_ = 0, xferCo_ = 0;
  double xferD_ = 6e-6, xferTau_ = 50e-6;
  bool xferMirror_ = false, xferEarly_ = false;
  double xferQT_[kStrings][kXferQ] = {}, xferLT_[kStrings] = {}, xferTrigT_ = 0;
  float xferQA_[kStrings][kXferQ] = {}, xferL_[kStrings] = {}, xferM_[kStrings] = {}, xferF_[kStrings] = {};
  int xferQ0_[kStrings] = {}, xferQN_[kStrings] = {};
  bool xferMOk_[kStrings] = {}, xferTr_[kStrings] = {};  // (xferTr_: the slip's friction still falling)
  float xferDrop_[kStrings] = {}, xferPk_[kStrings] = {}, xferCapt_ = 0;  // (the fall so far, its peak rate; the capture's share)
  double xferRef_ = 11.2e-6;  // (s: the dip is k x ref x the fall's rate, a slip of typical sharpness k x its fall)
  // (PJ_TAIL_ROCK: the tailpiece about its long axis: moment of inertia, spring, damping; angle, its speed and
  // acceleration)
  float tailRockI_ = 0, tailRockK_ = 0, tailRockC_ = 0, rockTh_ = 0, rockW_ = 0, rockA_ = 0;
  void dsFeet(const float* slopeY, const float* slopeZ, const float* tension, const float* pullB, float dt, float lever);
  // The hair across its width in bands (PJ_BOW_BANDS = N, 1 the one contact as before; research/bow_width.md): the
  // ribbon's touching part cut into N bands, each at its own distance from the bridge, pressed by its share of the
  // weight (flat: even; tilted: setBowTilt's rising pressure), with its own grip and slip, its own rosin flicker, and
  // each band's hairs a spring and dashpot of their own along the stroke (Matusiak & Chatziioannou 2024: K w, D w a
  // band w wide). The string's modes are driven at each band by its own shape; the bands meet through the string (its
  // give from one band to another, Ys) and through the hair. Per string: each band's shape, the give between them, the
  // bridge's frame there, its share of the weight, its distance from the bridge; its flicker, last friction, its hairs'
  // give (displacement, velocity), its grip's margin; slipping; the transfer's arrivals and dip, band by band.
  static constexpr int kBandMax = 16;  // (one AVX-512 vector of floats; a section's seats 8, half of one)
  int nBand_ = 1;
  float bandK_ = 0, bandD_ = 0, bandKs_ = 0, bandFlickE_ = 1, bandXs_ = 0;
  double bandCohere_ = 0;
  bool bandCommon_ = false, bandWave_ = false;
  struct Bands {
    int n = 1;  // (this string's bands: Bass::bandShapes, at most nBand_)
    alignas(64) float shape[kBandMax][kModes] = {};
    alignas(64) float Ys[kBandMax][kBandMax] = {};
    alignas(64) float br[kBandMax] = {};
    alignas(64) float wt[kBandMax] = {};
    alignas(64) float at[kBandMax] = {};
    alignas(64) float noise[kBandMax] = {};
    alignas(64) float f[kBandMax] = {};
    alignas(64) float hw[kBandMax] = {};
    alignas(64) float hv[kBandMax] = {};
    alignas(64) float hvPrev[kBandMax] = {};
    alignas(64) float margin[kBandMax] = {};
    alignas(64) float qA[kBandMax][kXferQ] = {};
    alignas(64) float dip[kBandMax] = {};
    alignas(64) float fa[kBandMax] = {};
    alignas(64) double qT[kBandMax][kXferQ] = {};
    alignas(64) double dipT[kBandMax] = {};
    // (the give's inverse with every band sticking, kept while the shapes (ver), the shared give and the hairs' are
    // as they were)
    alignas(64) double yInv[kBandMax][kBandMax] = {};
    alignas(64) double hM[kBandMax][kBandMax] = {};  // (the hairs' implicit step's inverse; hRow its rows' sums)
    alignas(64) double hRow[kBandMax] = {};
    double hWb = -1;
    int hN = 0;
    bool hOk = false;
    alignas(64) int q0[kBandMax] = {};
    alignas(64) int qn[kBandMax] = {};
    alignas(64) unsigned rel[kBandMax] = {};
    alignas(64) unsigned trig[kBandMax] = {};
    alignas(64) bool slip[kBandMax] = {};
    alignas(64) bool tr[kBandMax] = {};
    float flick = 1;
    alignas(64) float nK[kBandMax][kBandMax] = {};  // (the rosin patches' kernel across the bands, bandShapes)
    // (the same tables a band per lane, for Bass::bandContact's AVX-512 sums: each mode's shape over the bands, 16 floats
    // a row; the kernel, the hairs' step and the give's inverse transposed, a column of them a row)
    alignas(64) float shT[kModes][kBandMax] = {};
    alignas(64) float nKT[kBandMax][kBandMax] = {};
    alignas(64) double hMT[kBandMax][kBandMax] = {};
    alignas(64) double yInvT[kBandMax][kBandMax] = {};
    double hairAt = 0;  // (where on the hair the string is, m: the bow's travel; PJ_BOW_ROSIN_ALONG)
    unsigned ver = 0, yVer = ~0u;
    double yYc = 0, yYl = 0;
    int yN = 0;
    bool yOk = false;
  };
  Bands bands_[kStrings];
  Rng bandRng_[kStrings][kBandMax];
  alignas(64) float bandShY_[kModes] = {}, bandShZ_[kModes] = {};
  FILE* bandLog_ = nullptr;
  void seedBands(unsigned s);
  // (PJ_NOTE_SEEDS: the noise streams drawn anew for a stroke starting at `when` (10 ms units), so an edit of one note
  // leaves the later notes' noise as it was: nuotintaja's judge, 2026-12-11)
 public:
  void noteSeed(unsigned when);
 private:
  void bowSetup();  // (the bowed set: the double stops' and the bands', BassSpec::bowNew; bowNew_)
  bool bowNew_ = false;
  void bandShapes(Str& s, const double* taper, double x);
  int bandCount(const Str& s) const;  // (a string's bands: no narrower than its waves' travel in a step allows)
  float bandContact(int si, Str& s, float ac, float Yc, float base, float turnK, float bay, float baz, float dt);
  // The rosin's coat under each band (PJ_BOW_ROSIN_VAR, PJ_BOW_ROSIN_ALONG; Bass::seedBands): each band's static and
  // sliding friction x its own factor, drawn once for the bow; along the hair, a value a band a knot kRosinKnot apart,
  // the band's friction x (1 + along x it) where the string is on the hair now.
  static constexpr int kRosinKnots = 32;
  static constexpr double kRosinKnot = 0.02;
  alignas(64) double rosinS_[kBandMax] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
  alignas(64) double rosinD_[kBandMax] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
  alignas(64) double rosinK_[kRosinKnots][kBandMax] = {};
  double rosinVar_ = 0, rosinAlong_ = 0;
  // (the flicker's parts, PJ_BOW_BAND_NOISE: its size x; _COMMON: the whole ribbon's share)
  double bandNoiseG_ = 1, bandNoiseC_ = 0, bandNoiseP_ = 1;
  void bandDrive(int si, const Str& s, float f, float* drive);
};

}  // namespace pajupilli
