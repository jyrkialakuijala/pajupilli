// The one who blows: what the flutist (player.h), the reed player (reedplayer.h) and the horn
// player (hornplayer.h) are before their own lips. A player of a wind has lungs that push fast
// and let go slower, a tongue that seals and opens, a breath support that is never quite still,
// a vibrato of the body, a tongue that can flutter, and fingers that hold more than one key at
// a time. These were written three times, once in each player, the same; they are here once.
// The lips, the reed, the jet, and what each articulation does to them stay each player's own.
#pragma once

#include <algorithm>
#include <cmath>

#include "knob.h"
#include "performer.h"
#include "rng.h"
#include "windshape.h"

namespace pajupilli {

class WindPlayer : public Performer {
 public:
  double bendCents() const override { return 0; }  // (the wheel the lips' roll, not cents)
  explicit WindPlayer(Tube& t) : Performer(t) {}
  // What the player does now, for -out_mp4's tile (src/windtile.h), read only. The pose is the one the room hears
  // (Tube::setPose, setBellPose); an instrument that sounds from one still point says so (moves false).
  virtual void windNow(WindFrame* f) const {
    f->on = note_ >= 0 && lung_ > 0;
    f->lung = float(lung_);
    f->vib = float(vibNow_), f->vibDepth = float(vibWide_);
    f->moves = project_;
    if (project_) f->down = float(projPosed_[0]), f->side = float(projPosed_[1]);
  }

 protected:
  // The keys held, and their order: a key let go falls back to the one pressed before it.
  int held_[128] = {};
  int stackTop_ = 0, stack_[16];
  int keyVel_ = 64;
  void pressKey(int midi) {
    if (midi < 0 || midi > 127) return;
    held_[midi] = 1;
    // Deduplicate midi in stack_ before pushing so overlapping note-ons never overflow stack_[16] (PJ_WIND_STACK=1).
    static const bool kDedup = knob("PJ_WIND_STACK", 1) > 0;
    if (kDedup) {
      int w = 0;
      for (int r = 0; r < stackTop_; ++r)
        if (stack_[r] != midi) stack_[w++] = stack_[r];
      stackTop_ = w;
    }
    if (stackTop_ < 16) stack_[stackTop_++] = midi;
  }
  void liftKey(int midi) {
    if (midi < 0 || midi > 127) return;
    held_[midi] = 0;
    int w = 0;
    for (int r = 0; r < stackTop_; ++r)
      if (stack_[r] != midi) stack_[w++] = stack_[r];
    stackTop_ = w;
  }

  // The lungs' pressure now, following its target: a fast push (lungAttack_, set by the
  // articulation), a slower release (release_).
  double lung_ = 0, lungAttack_ = 0.008;
  void fillLungs(double dt, double target) {
    const double tc = target > lung_ ? lungAttack_ : release_;
    lung_ += (1 - std::exp(-dt / tc)) * (target - lung_);
  }
  // Time on the note, since the air stopped, since the last slur (s).
  double sinceOn_ = 0, sinceOff_ = 1e9, sinceSlur_ = 1e9;
  // The tongue: sealed for tongueClosed_ while the mouth fills, opening over tongueRelease_; what
  // it leaves open in a brushed join (tongueFloor_).
  double tongueClock_ = 1e9, tongueClosed_ = 0.004, tongueRelease_ = 0.004, tongueFloor_ = 0;
  // The key's velocity as dynamics: an accent's overshoot, and an offset that follows its target
  // in 60 ms.
  double velAccent_ = 0, velDyn_ = 0, velDynTarget_ = 0;
  // (a held part's accent the attack's alone (bodyNext): the air at the key's velocity for PJ_VELBODY_HOLD, then
  // let go to the body's; armBody after velDynTarget_ is set, with the body velocity asked, 0: none)
  // (and the body's course over the note, bodyCourseNext: the body's velocity moving after the attack, src/bodycourse.h)
  double bodyDyn_ = 0, bodyIn_ = -1, velLag_ = 0.06;  // (velLag_: the air's lag to its target, s)
  BodyCourse course_;
  double courseAge_ = 0;
  void armBody(int body) {
    static const double kHold = knob("PJ_VELBODY_HOLD", 0.04);
    bodyIn_ = -1;
    if (body > 0) course_ = nextCourse_;
    else course_ = BodyCourse{};
    nextCourse_ = BodyCourse{};
    courseAge_ = 0;
    if (body > 0) {
      bodyDyn_ = kVelDyn_ * (body - 64) / 63.0;
      // (PJ_WIND_LONG_HOLD: opt-in (0 default, since director.cc PJ_VELBODY_LONG=1 already preserves
      // whole notes >= 2.5..3.5 beats without overriding PJ_VELBODY on 2-beat half-note accents).)
      static const bool kLongHold = knob("PJ_WIND_LONG_HOLD", 0) > 0;
      if (kLongHold && nextSfzHold_ < 0 && !course_.on() && cued_ && cue_.v[kCueNoteLen] >= 0.55f && velDynTarget_ > bodyDyn_)
        bodyDyn_ = 0.5 * (bodyDyn_ + velDynTarget_);
      bodyIn_ = nextSfzHold_ >= 0 ? nextSfzHold_ : kHold;
    }
    // (a sforzando's air let go at its own pace, the conductor's (Performer::sforzandoNext); else the usual 60 ms)
    velLag_ = body > 0 && nextSfzTau_ > 0 ? nextSfzTau_ : 0.06;
    nextSfzHold_ = nextSfzTau_ = -1;
  }
  void followVelocity(double dt) {
    // (the course led by the air's own lag, below: PJ_BELL_LEAD s)
    static const double kLead = knob("PJ_BELL_LEAD", 0.04);
    if (course_.on()) {
      courseAge_ += dt;
      if (bodyIn_ < 0) velDynTarget_ = bodyDyn_ + kVelDyn_ * course_.at(courseAge_ + kLead) / 63.0;
    }
    if (bodyIn_ >= 0 && (bodyIn_ -= dt) < 0) velDynTarget_ = bodyDyn_ + kVelDyn_ * course_.at(courseAge_ + kLead) / 63.0;
    velDyn_ += (1 - std::exp(-dt / velLag_)) * (velDynTarget_ - velDyn_);
  }
  // (each instrument's own figures: the pressure's law with the dynamics, the velocity's share, the scale)
  double kDynP_, kVelDyn_, kP_;

  // The player's own noise and the slow wander made of it: two-pole low-passed noise, ~1 Hz
  // (the breath's support) and ~2 Hz (the lips, the aim); wanderAt for one more of a player's own.
  Rng rng_{streamSeed(Stream::kWindPlayer, 0)};
  double urand() { return rng_.sym(); }  // -1 .. 1
  double w1a_ = 0, w1b_ = 0, w2a_ = 0, w2b_ = 0;
  void wanderAt(double& a, double& b, double hz, double dt) {
    const double k = 1 - std::exp(-2 * M_PI * hz * dt);
    a += k * (urand() * std::sqrt(1 / k) * 0.7 - a);
    b += k * (a - b);
  }
  void wanderOn(double dt) {
    wanderAt(w1a_, w1b_, 1.0, dt);
    wanderAt(w2a_, w2b_, 2.0, dt);
  }

  // Its own vibrato (performer.h: Vibrato), turned a block: the director's delay where there is
  // one, the rate drifting a little with the lips' wander, the breath's support. Returns the
  // pulse (-1 .. 1); its depth now as a share of the lungs' pressure.
  Vibrato vib_;
  double vibNow_ = 0, vibWide_ = 0;  // (its pulse and its depth as played this block, whoever makes it: windNow)
  double turnVibrato(double dt) {
    vib_.cueFrom(vibFrom_);
    return vib_.step(dt, vibRate_ * (1 + 0.05 * wander_ * w2b_), sinceOn_, std::clamp(dyn_ + breathCtl_, 0.0, 1.0), wander_);
  }
  double vibratoDepth() const { return vibOut() * vibOrWheel() * vib_.depthMul * vib_.env(); }
  double wheelVibratoDepth() const { return vibOut() * wheelVib() * vib_.depthMul * vib_.env(); }  // (the mod wheel's alone)

  // Flutter tongue: the tip trills against the ridge (~27 Hz, this player's own rate; x rate:
  // a player whose flutter drifts). Multiplies the tongue's opening.
  double flutterPhase_ = 0, flutterRate_ = 27;
  void flutterTongue(double dt, double rate, double& tongue) {
    if (flutter_ <= 0) return;
    flutterPhase_ += 2 * M_PI * flutterRate_ * rate * dt;
    if (flutterPhase_ > 2 * M_PI) flutterPhase_ -= 2 * M_PI;
    tongue *= 1 - flutter_ * 0.5 * (1 + std::sin(flutterPhase_));
  }

  // A seeded player's own ways (seed(), after its noise is reseeded): the vibrato's rate +-8 %
  // and depth +-15 %, the flutter 23 .. 31 Hz, both starting at a random point of their cycles.
  void ownWays() {
    vib_.rateMul = 1 + 0.08 * urand();
    vib_.depthMul = 1 + 0.15 * urand();
    flutterRate_ = 27 + 4 * urand();
    vib_.setPhase(M_PI * (1 + urand()));
    flutterPhase_ = M_PI * (1 + urand());
  }

  // A slur's gesture (src/slurs.h): the air pushed or eased, the lips' overshoot, the dip, each
  // with its time; and a practised slur's lead: the fingers go when leadLeft_ runs out.
  double slurAir_ = 0, slurLip_ = 0, slurDip_ = 0, slurAirT_ = 0.03, slurLipT_ = 0.03, slurDipT_ = 0.08;
  double leadLeft_ = 0, leadSpeed_ = 1;
  const char* leadHoles_ = nullptr;
};

}  // namespace pajupilli
