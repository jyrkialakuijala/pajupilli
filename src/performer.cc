#include "performer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "knob.h"
#include "vmath.h"
#include "maqam.h"

namespace pajupilli {

Performer::Performer(Tube& t) : tube_(t), inst_(t.instrument()), fs_(t.fs()) {
  for (int i = 0; i < 128; ++i) coverTrim[i] = coverLoTrim[i] = coverHiTrim[i] = pressTrim[i] = jetTrim[i] = dampTrim[i] = 1;
  for (float& c : contactTrim) c = 1;
  for (float& c : lip2Trim) c = 1;
  for (int& f : fingering) f = 0;
  for (double& d : dynLo) d = 0;
  for (double& d : dynHi) d = 1;
  kRetongue_ = knob("PJ_RETONGUE", 100);  // an overlapped key this hard is tongued
  kDvTongue_ = knob("PJ_DVTONGUE", 30);   // ... or this much harder than the key before
  kDvGlide_ = knob("PJ_DVGLIDE", 30);     // an overlapped key this much softer ...
  kGlideVel_ = knob("PJ_GLIDEVEL", 45);   // ... and this soft at most glides (a deliberate touch)
  kGlide_ = knob("PJ_GLIDE", 1);          // the glide's time (x; 0: never glide)
  kStaccato_ = knob("PJ_STACCATO", 0.12); // held shorter than this (s): a tongue stop
  kDetache_ = knob("PJ_DETACHE", 0.08);   // a gap shorter than this (s): "du"
  release_ = knob("PJ_RELEASE", 0.030);   // the breath's release (s; knob 7 live)
}

Performer::Articulation Performer::articulate(int midi, int velocity, bool overlap) {
  const Articulation a = decide(midi, velocity, overlap);
  lastArt_ = a;
  return a;
}

Performer::Articulation Performer::decide(int midi, int velocity, bool overlap) {
  const int prev = note_;
  const double dv = velocity - lastVel_;
  lastVel_ = velocity;
  lastOnAt_ = now_;
  stopping_ = false;
  cancelGlide();
  const double hard = std::max(0.3, hardness_);
  if (overlap && prev >= 0) {
    if (velocity >= kRetongue_ / hard || dv >= kDvTongue_) return kArtTongueLegato;
    // A glide is a gesture: the new key pressed very softly while the old one
    // is held (ordinary legato varies by 30 in velocity: it must not glide).
    const double zahfa = cued_ ? double(cue_.v[kCueSlide]) : 0.0;  // (the director asks for a slide: src/zahfa.h)
    if (kGlide_ > 0 && (zahfa > 0 || (dv <= -kDvGlide_ && velocity <= kGlideVel_)) && prev != midi && std::abs(midi - prev) <= 12) {
      // Can the pitch glide? A pan flute's pipes cannot; a jet's register
      // change on the same fingering is a jump, not a glide (a brass player's
      // lips glide through the partials: a rip).
      const NoteInfo *a = played(prev), *b = played(midi);
      const bool pipes = inst_.design && inst_.design->nPipes > 0;
      const bool jet = inst_.kind == Kind::kFlute || inst_.kind == Kind::kDuct || inst_.kind == Kind::kEndBlown;
      const bool same = a && b && std::strcmp(a->holes, b->holes) == 0;
      // (A pan flute's glide is a run: the jet slides over the pipes between, each sounding briefly;
      // the player plays it, src/player.cc. PJ_PAN_RUNS=0: a plain slur, as before 2026-12-03.)
      static const bool kRuns = knob("PJ_PAN_RUNS", 1) > 0;
      if (pipes && kRuns && std::abs(midi - prev) >= 3) {
        runFrom_ = prev;
        return kArtSlur;
      }
      if (!pipes && !(jet && same)) {
        glideFrom_ = prev;
        glideT_ = 0;
        glideEar_ = earCorr_;
        const double soft = std::clamp((-dv - kDvGlide_) / 40, 0.0, 1.0);
        glideDur_ = kGlide_ * (0.06 + 0.025 * std::abs(midi - prev)) * (1 + soft);
        glideCurve_ = 1;
        if (zahfa > 0) {
          glideDur_ = kGlide_ * zahfa;
          glideCurve_ = midi > prev ? 1.7 : 0.8;
        }
        holeGlide_ = midi > prev ? glideDur_ : -glideDur_;
        return kArtGlide;
      }
    }
    return kArtSlur;
  }
  if (blowing_ || now_ - lastOffAt_ < kDetache_) return velocity > 90 / hard ? kArtTu : kArtDu;
  // (Hardness raises the breath attack's limit and lowers the accent's: over about 1.6 they cross, and the breath
  // test, first, took every stroke under 35 x hardness, the ones hard enough for an accent too. An accent cue from
  // the director gives up to 1.9. Now a stroke over the accent's limit is an accent, whatever the breath's limit.)
  if (velocity < 35 * hardness_ && !(velocity > 90 / hard)) return kArtBreath;
  if (velocity > 90 / hard) return kArtAccent;
  return kArtTu;
}

void Performer::released() {
  lastOffAt_ = now_;
  if (now_ - lastOnAt_ < kStaccato_) {
    stopping_ = true;
    stopClock_ = 0;
  }
}

double Performer::glideMix() const {
  if (!gliding()) return 1;
  const double t = glideCurve_ == 1 ? glideT_ / glideDur_ : std::pow(glideT_ / glideDur_, glideCurve_);
  return t * t * (3 - 2 * t);
}

double Performer::glideCover(int note, double dyn) const {
  if (!gliding()) return 1;
  return std::exp((1 - glideMix()) * (std::log(coverAt(glideFrom_, dyn)) - std::log(coverAt(note, dyn))));
}

double Performer::coverAt(int note, double dyn) const {
  // (A brass note's lips where the calibration centred them in tune, tenth by tenth of the
  // dynamics, between them log-linear, beyond the last reached that one's: PJ_BRASS_LIPCURVE=1, a
  // trial 2026-12-03 (off: the line from mezzo-forte to the loudest). On, the trumpet, trombone and
  // tuba keep within +-2 c from v40 to v110 where the line went +5..+13, but the horn's held F#4
  // and A4 at 0.9 waver 21-29 c, the trombone's repeats spread 1.3 dB, the pop section's balance
  // falls to +3.2 dB: not yet.)
  static const bool kCurve = knob("PJ_BRASS_LIPCURVE", 0) > 0;
  static_assert(Calibration::kCurve > 5, "the lip curve's middle point, index 5, is the anchor below");
  note = std::clamp(note, 0, 127);  // (both ways below read 128-key tables)
  if ((kCurve || lipCurve_) && note >= 0 && note < 128 && coverCurve[note][5] > 0) {
    const float* c = coverCurve[note];
    const double x = std::clamp(dyn, 0.0, 1.0) * (Calibration::kCurve - 1);
    int a = std::min(int(x), Calibration::kCurve - 1), b = std::min(a + 1, Calibration::kCurve - 1);
    while (a > 0 && !(c[a] > 0)) --a;
    while (b < Calibration::kCurve - 1 && !(c[b] > 0)) ++b;
    if (!(c[a] > 0)) { a = 5; while (a > 0 && c[a - 1] > 0) --a; }  // (under the softest reached: it)
    if (!(c[b] > 0)) { b = 5; while (b < Calibration::kCurve - 1 && c[b + 1] > 0) ++b; }  // (over the loudest)
    if (x <= a || a == b) return c[a];
    if (x >= b) return c[b];
    return std::exp(std::log(c[a]) + (std::log(c[b]) - std::log(c[a])) * (x - a) / (b - a));
  }
  const double lo = std::max(dynLo[note], 0.15);
  const double cl = std::log(coverLoTrim[note]), cm = std::log(coverTrim[note]), ch = std::log(coverHiTrim[note]);
  const double ct = dyn < 0.5 ? cl + (cm - cl) * std::clamp((dyn - lo) / std::max(0.5 - lo, 1e-3), 0.0, 1.0)
                              : cm + (ch - cm) * std::min(1.0, (dyn - 0.5) / (kCalDynHi - 0.5));
  return std::exp(ct);
}

// The pitch of the note, from a band-pass around it: each upward zero crossing
// gives one period; the control follows the error (the lips move slowly, like
// an ear correcting, so a fast trill is barely touched and a held note settles).
void Performer::listen(const float* x, int m, double& corr, double cents, double clock, double slope,
                       double tau, double dead, double range) {
  const double f0 = inst_.droneLo >= 0 ? tunedHz(note_) : blownHz(note_), w = 2 * M_PI * f0 / fs_;
  const double ft = f0 * std::exp2(cents / 1200);  // where the ear wants it
  const double r = std::exp(-M_PI * f0 / (3 * fs_));  // Q 3
  const double a1 = 2 * r * std::cos(w), a2 = -r * r;
  for (int k = 0; k < m; ++k) {
    const double y = (1 - r) * x[k] + a1 * bp1_ + a2 * bp2_;
    bp2_ = bp1_;
    bp1_ = y;
    const double t = clock * fs_ - m + k;  // samples on the note
    if (prevBp_ < 0 && y >= 0) {
      const double tc = t - 1 + prevBp_ / (prevBp_ - y);
      if (lastCross_ >= 0 && clock > 0.02) {  // past the note's own start
        const double f = fs_ / (tc - lastCross_);
        if (f > f0 / 1.3 && f < f0 * 1.3) {
          double err = 1200 * std::log2(f / ft);
          heard_ = err;
          if (std::fabs(err) > range) err = 0;
          err = err > dead ? err - dead : err < -dead ? err + dead : 0;
          corr -= err / slope * (1 / f) / tau;
          corr = std::clamp(corr, -0.4, 0.4);
        }
      }
      lastCross_ = tc;
    }
    prevBp_ = y;
  }
}

// A lead turned into the room as a singer turns (Performer::projectOn). Its beam (Tube::beamOn: the highs over 1.5 kHz
// a broad beam, over 4 kHz a narrower one, the lows nearly round) is calibrated facing the microphones; the player:
//   - each phrase (a note after 0.3 s or more of rest, or the director's phrase start) faces a new way, 4-14 degrees
//     to one side, mostly the other side from the last phrase's (a singer addressing another part of the room);
//   - lifts the beam towards the room as the playing grows loud, on the phrase's crest and an accent (up to ~10
//     degrees), and bows out of it into a phrase's end (12 degrees down, half way back to the middle), resting a
//     little low between phrases;
//   - drifts slowly within a phrase (+-2 degrees, ~0.1 Hz): never quite still.
// The pose follows as a body moves (0.35 s twice over; the turn 0.8 s twice). PJ_LEAD_PROJECT scales the motion.
void Performer::projectOn(uint64_t seed) {
  project_ = true;
  projRng_.reseed(seed);
  projDrift_ = 2 * M_PI * projRng_.unit();
}

void Performer::project(const float* out, int n) {
  if (tube_.beamBands() <= 0) return;
  // (a bell beamed and posed but not turned by the phrases, fed at the output's rate: the resampled tuba's, its bell up,
  // src/midifile.cc; before 2026-12-06 such a beam's bands were never fed, nobody's but the turned leads')
  if (!project_) {
    if (tube_.beamAtOut()) tube_.feedBeam(out, n);
    return;
  }
  static const double kScale = knob("PJ_LEAD_PROJECT", 1.0);
  constexpr double deg = M_PI / 180;
  const double dt = n / (tube_.beamAtOut() ? 48000.0 : fs_);  // (fed at the output's rate: a resampled model)
  const bool on = projectSounding();
  if (on && projNote_ < 0) {  // (a note from silence: a new phrase after a rest, or the director's start)
    const bool start = projRest_ >= 0.3 || (cued_ && cue_.v[kCuePhraseStart] > 0.5f);
    if (start) {
      const double away = (4 + 10 * projRng_.unit()) * deg;
      const double sideNow = projSideTo_ >= 0 ? 1 : -1;
      projSideTo_ = (projRng_.unit() < 0.75 ? -sideNow : sideNow) * away;
    }
    projOn_ = 0;
  }
  projNote_ = on ? std::max(note_, 0) : -1;
  if (on) { projOn_ += dt; projRest_ = 0; }
  else projRest_ += dt;
  double down = 5 * deg, side = 0.4 * projSideTo_;  // (between phrases: resting a little low, nearer the middle)
  if (on || projRest_ < 1.0) {
    const double loud = std::clamp(dyn_ + breathCtl_, 0.0, 1.0);
    const double accent = cued_ ? std::max(0.0, double(cue_.v[kCueAccent])) : 0.0;
    const bool crest = cued_ && cue_.v[kCueClimax] > 0.5f, ending = cued_ && cue_.v[kCuePhraseEnd] > 0.5f;
    down = -12 * deg * (loud - 0.5) - 3 * deg * accent - (crest ? 4 * deg : 0.0);
    side = projSideTo_;
    // (the bow out of a phrase over 0.8 s from where its ending is cued: counted from the phrase's start until
    // 2026-12-18, which made it a step for every phrase longer than that)
    projEnding_ = ending ? projEnding_ + dt : 0;
    if (ending) {
      const double e = std::min(1.0, projEnding_ / 0.8);
      down += 12 * deg * e;
      side *= 1 - 0.5 * e;
    }
    if (!on) down = projDown_[0];  // (a short rest: held where it was)
  }
  // (not wrapped at 2 pi: sin(1.3 x) below does not repeat there, and the pose stepped a degree every 10 s)
  projDrift_ += dt * 2 * M_PI * 0.1;
  down += 1.0 * deg * std::sin(1.3 * projDrift_);
  side += 2.0 * deg * std::sin(projDrift_);
  down = std::clamp(kScale * down, -20 * deg, 25 * deg);
  side = std::clamp(kScale * side, -20 * deg, 20 * deg);
  const double a = 1 - std::exp(-dt / 0.35), b = 1 - std::exp(-dt / 0.8);
  projDown_[0] += a * (down - projDown_[0]);
  projDown_[1] += a * (projDown_[0] - projDown_[1]);
  projSideS_[0] += b * (side - projSideS_[0]);
  projSideS_[1] += b * (projSideS_[0] - projSideS_[1]);
  if (std::abs(projDown_[1] - projPosed_[0]) > 0.15 * deg || std::abs(projSideS_[1] - projPosed_[1]) > 0.15 * deg) {
    projPosed_[0] = projDown_[1];
    projPosed_[1] = projSideS_[1];
    tube_.setBellPose(projDown_[1], projSideS_[1]);
    static const bool kLog = std::getenv("PJ_PROJECT_LOG") != nullptr;
    if (kLog)
      std::fprintf(stderr, "  (project %s %p %.3f: down %+.1f, side %+.1f degrees%s)\n", inst_.name, static_cast<void*>(this), now_,
                   projDown_[1] / deg, projSideS_[1] / deg, on ? "" : ", resting");
  }
  tube_.feedBeam(out, n);
}

}  // namespace pajupilli
