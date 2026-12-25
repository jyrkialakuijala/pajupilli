// The GM sound effects (121-128) as physical systems (the ensemble's
// -inst fret-noise, breath-noise, seashore, bird-tweet, telephone,
// helicopter, applause, gunshot), on the modal instrument's frame
// (modalinst.h):
//
//   - fret-noise: a fingertip sliding along a wound guitar string: each
//     winding it crosses knocks the string (at the slide's speed / the
//     winding's pitch, 0.25 mm: a squeak from ~1 to ~6 kHz), the string and a
//     guitar body (modal.h) ring with it.
//   - breath-noise: the choir's singer (singer.h, a puhuja-like tract) with
//     the folds held apart: the glottis's turbulence through the tract, the
//     key choosing the mouth's shape (u .. i).
//   - seashore: a wave breaking is bubbles: each rings at Minnaert's
//     frequency (f = 3.26 / R, R the radius in m), damped and chirping upward
//     (van den Doel 2005), their sizes from a power law, their rate following
//     the wave (the crash, the wash, the backwash), a wave every 7-11 s.
//   - bird-tweet: the syrinx's labia, a self-sustained valve (a van der Pol
//     oscillator: x'' - mu (p - x^2) x' + w^2 x = 0, p the air sac's
//     pressure, w the syringeal muscles' tension), driven by gestures (Gardner
//     et al. 2001: a syllable a pressure pulse and a tension sweep), the
//     beak's tract a resonance that follows the note.
//   - telephone: a polarised ringer: the ring current (20 Hz, while the key
//     is held, coming up as fast as it was struck) through the coils turns
//     the armature against its spring; on it a
//     long arm (a spring of its own) and a steel ball that bounces off one
//     small steel gong into the other, uncontrolled, the swing taking a few
//     cycles to build into the ring's 40 strokes a second and coasting down
//     when let go (Hertz contacts, solved with each step); at rest the ball
//     lies on the gong nearest it, damping it. One key: two gongs, the key's
//     and a minor third over it; two keys: a gong for each; three or more:
//     the ball goes round all of them, a gong a stroke. Keys changed while
//     held: the gongs slide to the new ones as they ring; let go, they stay. Each gong 16 modes
//     of 4 numbers (frequency, decay, its shape where the ball strikes, its
//     radiation).
//   - helicopter: the main rotor's blades slapping their tip vortices once a
//     passage (a sharp pressure pulse, ~20 Hz), their thickness noise, the
//     tail rotor (~100 Hz), the turbine's whine; spinning up and down.
//   - applause: an audience of up to 960 clappers (40 rows x 24 seats, the
//     key filling it from the front), each its own hands (Peltola et al.
//     2007: the air between the palms a Helmholtz resonance, 0.7-2.5 kHz,
//     Q 3-10, struck by the hands' impact) and place; most keep their own
//     rhythm (3.5-6 Hz, jittered), some seek the beat: slower (2-2.6 Hz, the
//     period doubling Neda et al. 2000 measured in rhythmic applause), their
//     phases pulled toward their nearest fellow seekers' and the hall's beat
//     (Kuramoto). A hard key while they clap: 1-3 of them shout "bravo"
//     (the singer's tract, its lips and tongue tip closing: b, r, v).
//   - gunshot: the bullet's shock (an N-wave, ~0.3 ms) arriving first, then
//     the muzzle blast (Friedlander's wave: p(t) = P (1 - t/T) e^(-b t/T),
//     T 1.5-4 ms), its reflection from the ground.
#pragma once

#include <cstdint>
#include <vector>

#include "modal.h"
#include "singer.h"

namespace pajupilli {

class Sfx {
 public:
  enum Type { kFret, kBreath, kSea, kBird, kPhone, kHeli, kApplause, kGun };
  Sfx(Type t, double fs);
  // Another voice (a render's voice number): its own noise and shouts; the first keeps the old.
  void seed(unsigned s) {
    if (s == 0) return;
    rng_.reseed(streamSeed(Stream::kSfxNoiseVoice, s));
    shoutRng_.reseed(streamSeed(Stream::kSfxShoutVoice, s));
  }
  void noteOn(int midi, double vel, double keyVel = -1);  // keyVel: the key's own, 0..1, before the channel's volume (-1: vel)
  void noteOff(int midi);
  float sample(float* side);  // one sample (pressure-like); its left-right difference
  void reset();
  // Applause: is the hall clapping; a shout of "bravo" from 1-3 of them
  // (strength 0..1: how many, how loud).
  bool applauding() const;
  void bravo(double strength);

 private:
  float urand() { return rng_.uniform(); }  // -1 .. 1
  float u01() { return 0.5f * (urand() + 1); }
  Type t_;
  double fs_, dt_;
  Rng rng_{271828};
  int key_ = 60;
  double vel_ = 0.5, clock_ = 0, keyVel_ = 0.5, letGo_ = 1e9, clapMean_ = 1;
  bool held_ = false;
  ModalSet set_;
  Singer singer_;
  int ctl_ = 0;
  // fret-noise
  double slideT_ = 1e9, slideDur_ = 0.3, vMax_ = 0.5, windPh_ = 0;
  // (the fret noise's string: 0 the low E, 1 the A, 2 the D, chosen by the key; -1 none yet)
  int fretString_ = -1;
  double winding_ = 0.00025;  // its winding wire's pitch along the string (m)
  void fretStringOn(int s);
  bool bodySet_ = false;
  int built_ = 0;  // (the strings built, a bit each)
  // breath-noise / helicopter / applause / seashore: an envelope 0..1 and precomputed per-sample alphas
  double env_ = 0;
  double breathOnA_ = 0, breathOffA_ = 0, phoneOnA_ = 0, phoneOffA_ = 0, restOnA_ = 0, restOffA_ = 0;
  double heliOnA_ = 0, heliOffA_ = 0, hissLpA_ = 0.6, hissHpA_ = 0.05, heliLpBase_ = 0.45, gunLpA_ = 0.85;
  // seashore
  struct Bubble { float re, im, c, s, decay, chirp, amp, pan, w; bool on; };  // (w: the rotation's angle a sample)
  std::vector<Bubble> bub_;
  double waveT_ = 0, wavePeriod_ = 9, waveSize_ = 1, hissLp_ = 0, hissHp_ = 0;
  double bubDc_ = 0, bubSdDc_ = 0, bubDcA_ = 0;  // (the bubbles' mean, mid and side: taken off; its step)
  // bird
  double bx_ = 0, by_ = 0, sylT_ = 1e9, sylDur_ = 0.06, gap_ = 0.04, fHi_ = 6000, fLo_ = 3000, birdF_ = 0, tract1_ = 0, tract2_ = 0;
  int syl_ = 0, sylN_ = 0;
  // The bird's songs (PJ_BIRD_SONGS): each key its own bird (its repertoire drawn from the key), three
  // songs of two or three phrases; a phrase is n syllables of one kind (a falling or rising sweep, a
  // whistle, a trill's quick notes), its length, gap and range. Held, it sings them in turn, never the
  // same twice running, with a pause between.
  struct BirdPhrase { int kind, n; double dur, gap, hi, lo; };
  struct BirdSong { BirdPhrase ph[3]; int n; };
  BirdSong songs_[3];
  int birdKey_ = -1, song_ = 0, phrase_ = 0;
  double songGap_ = 0.4, fHiWobble_ = 1;
  void birdOf(int midi);
  // telephone: the gongs' modes stepped exactly (2x2 per mode), the
  // armature and the ball on its arm (places, m from the middle, + toward
  // side 0; speeds), the ring current's envelope, its rise (s, by the
  // key's velocity) and phase, the ball's coming to rest on a gong. Up to 8
  // gongs, each tuned to a key (pitch: its MIDI key, -1 free); the ones the
  // ball goes round (ring_, by pitch: the held keys', or one key's and a
  // minor third over it), cur_ the one it struck last, from side lastSide_.
  struct Gong {
    static constexpr int kN = 16;
    float c00[kN], c01[kN], c10[kN], c11[kN], q[kN], v[kN], exc[kN], rad[kN], rest[kN];
    double pitch = -1, target = -1;  // (MIDI: where it is, where it slides to)
    int table = 0;
    float pan = 0;
    bool still = true;  // (nothing in it rings: not stepped)
  };
  static constexpr int kGongs = 8;
  Gong gong_[kGongs];
  int held_keys_[kGongs] = {}, nHeld_ = 0, ring_[kGongs] = {}, nRing_ = 0, cur_ = 0, lastSide_ = 1, glideCtl_ = 0;
  double ringRise_ = 0.05, armX_ = 0, armV_ = 0, ballX_ = 0, ballV_ = 0, ringEnv_ = 0, restEnv_ = 0, ringPh_ = 0;
  void tuneGong(Gong& G, double pitch, int table);
  int newGong(double pitch, int table, const int* busy, int nBusy);
  void ringSet();
  // (a short key: the ring relay holds the current on for PJ_PHONE_MINRING s from the ring's start,
  // the keys let go before it wait in phoneDefer_)
  double phoneT_ = 0;
  int phoneDefer_[kGongs] = {}, nDefer_ = 0;
  // helicopter
  double rotPh_ = 0, tailPh_ = 0, rotHz_ = 5, spin_ = 0, whinePh_ = 0, heliLp_ = 0;
  float pulseAmp_[8] = {};
  // (its flight, PJ_HELI_FLY: circling 60 m round a point 100 m off, 30 m up, at 35 m/s; the angle
  // round the circle, and the circle's centre's bearing)
  double orbAng_ = 0, orbDir_ = 1, orbBear_ = 0;
 public:
  bool flightAt(double* x, double* z) const;  // (the helicopter's place, m across and ahead; false: on the ground)
 private:

  // applause
  // applause: an audience (rows x seats), each clapper a phase oscillator
  // (its own rate, this beat's jitter); the ones who seek the beat pulled
  // toward their neighbours' phases (k > 0), the others keeping their own.
  struct Clapper {
    double rate, ph, beat, t, k, stopAt;
    float a1, a2, b0, y1, y2, amp, pan, x;
    float soft;  // the strength left as the applause fades out
    double cph, sph;  // cos, sin of 2 pi ph (this block's)
    int nb[6];
    bool on;
  };
  std::vector<Clapper> cl_;
  std::vector<int> ringing_;  // the clappers whose palms' air rings (or who clap within this block)
  // The shouters (puhuja's tract, singer.h, with its constrictions): each
  // "bra-vo" a score of the lungs, the folds' pitch, the vowel and the lips'
  // and tongue tip's closures.
  struct Shout {
    Singer v;
    double t = 1e9, f = 160, lung = 1500, note = 45;
    float pan = 0, gain = 1;
  };
  Shout shout_[3];
  int shoutCtl_ = 0, nextShout_ = 0;
  Rng shoutRng_{streamSeed(Stream::kSfxShout)};  // (their own: a shout leaves the clapping as it was)
  int clapCtl_ = 0;
  // gunshot
  double shotT_ = 1e9, shotT0_ = 0.002, shotP_ = 1, gunLp_ = 0;
  // (each shot's geometry, PJ_GUN_PLACES: the listener's distance, the crack's lead over the blast, the
  // ground reflection's delay and strength, the blast's level by the distance)
  double shotLead_ = 0.004, shotRefl_ = 0.0025, shotReflG_ = 0.5, shotAmp_ = 1;
};

}  // namespace pajupilli
