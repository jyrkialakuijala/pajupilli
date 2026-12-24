#include "performer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "knob.h"
#include "vmath.h"
#include "maqam.h"

#if defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__
#error "src/performer.cc requires -fno-finite-math-only so NaN/Inf ear recovery checks are not optimized away"
#endif

namespace pajupilli {

namespace {
constexpr double kPi = math::kPi;
}  // namespace

// PJ_LEAD_PROJECT: how far a solo lead turns (x; 0: it stands still, facing as it was measured).
static double leadProject() {
  static const double k = knobFrom("PJ_LEAD_PROJECT", 1.0, 0, false, "a non-negative projection scale");
  return k;
}

Performer::Performer(Tube& t) : tube_(t), inst_(t.instrument()), fs_(t.fs()) {
  for (int i = 0; i < 128; ++i) coverTrim[i] = coverLoTrim[i] = coverHiTrim[i] = pressTrim[i] = jetTrim[i] = dampTrim[i] = 1;
  for (float& c : contactTrim) c = 1;
  for (float& c : lip2Trim) c = 1;
  for (int& f : fingering) f = 0;
  for (double& d : dynLo) d = 0;
  for (double& d : dynHi) d = 1;
  struct DefaultKnobs {
    double retongue, dvTongue, dvGlide, glideVel, glide, staccato, detache, release;
  };
  static const DefaultKnobs kDef = [] {
    DefaultKnobs d;
    d.retongue = knob("PJ_RETONGUE", 100);  // an overlapped key this hard is tongued (0, "off": none for that)
    d.dvTongue = knob("PJ_DVTONGUE", 30);   // ... or this much harder than the key before (0, "off": none for that)
    if (d.retongue <= 0) d.retongue = 1e9;
    if (d.dvTongue <= 0) d.dvTongue = 1e9;
    d.dvGlide = knob("PJ_DVGLIDE", 30);     // an overlapped key this much softer (0, "off": none glides for that) ...
    if (d.dvGlide <= 0) d.dvGlide = 1e9;
    d.glideVel = knob("PJ_GLIDEVEL", 45);   // ... and this soft at most glides (a deliberate touch)
    d.glide = knob("PJ_GLIDE", 1);          // the glide's time (x; 0: never glide)
    d.staccato = knob("PJ_STACCATO", 0.12); // held shorter than this (s): a tongue stop
    d.detache = knob("PJ_DETACHE", 0.08);   // a gap shorter than this (s): "du"
    d.release = knobFrom("PJ_RELEASE", 0.030, 0, true, "a release's time (s)");  // the breath's release (s; knob 7 live)
    return d;
  }();
  kRetongue_ = kDef.retongue;
  kDvTongue_ = kDef.dvTongue;
  kDvGlide_ = kDef.dvGlide;
  kGlideVel_ = kDef.glideVel;
  kGlide_ = kDef.glide;
  kStaccato_ = kDef.staccato;
  kDetache_ = kDef.detache;
  release_ = kDef.release;
}

Performer::Articulation Performer::articulate(int midi, int velocity, bool overlap) {
  const Articulation a = decide(midi, velocity, overlap);
  lastArt_ = a;
  return a;
}

Performer::Articulation Performer::decide(int midi, int velocity, bool overlap) {
  const bool forcedGlide = nextGlide_;
  nextGlide_ = false;
  const int prev = note_;
  const double dv = velocity - lastVel_;
  if (!forcedGlide) lastVel_ = velocity;
  lastOnAt_ = now_;
  stopping_ = false;
  resetEar();
  const double at = gliding() ? glideNote() : prev;  // (the pitch sounding: a glide not yet home goes on from where it is)
  cancelGlide();
  const double hard = std::max(0.3, hardness_);
  if (overlap && prev >= 0) {
    // (the same key again, held by the pedal: no interval to slur. Until 2026-12-20 a soft or middling one was slurred
    // onto itself and not heard at all. PJ_WIND_RESTRIKE=0: as then.)
    static const bool kRestrike = knob("PJ_WIND_RESTRIKE", 1) > 0;
    if (kRestrike && prev == midi) return kArtTongueLegato;
    const double zahfa = cued_ ? double(cue_.v[kCueSlide]) : 0.0;  // (the director asks for a slide: src/zahfa.h)
    const NoteInfo *a = played(prev), *b = played(midi);
    const bool pipes = inst_.design && inst_.design->nPipes > 0;
    const bool jet = inst_.kind == Kind::kFlute || inst_.kind == Kind::kDuct || inst_.kind == Kind::kEndBlown;
    const bool same = a && b && std::strcmp(a->holes, b->holes) == 0;
    // Can the pitch glide? A pan flute's pipes cannot; a jet's register
    // change on the same fingering is a jump, not a glide (a brass player's
    // lips glide through the partials: a rip).
    const bool can = kGlide_ > 0 && prev != midi && std::abs(midi - prev) <= kGlideSpan && std::fabs(midi - at) <= kGlideSpan && !pipes && !(jet && same);
    static const bool kRuns = knob("PJ_PAN_RUNS", 1) > 0;
    const bool canRun = kGlide_ > 0 && pipes && kRuns && std::abs(midi - prev) >= 3 && std::abs(midi - prev) <= kGlideSpan;
    if (forcedGlide && can) {
      glideFrom_ = at;
      glideT_ = 0;
      glideEar_ = earCorr_;
      glideDur_ = kGlide_ * (0.06 + 0.025 * std::fabs(midi - at));
      glideCurve_ = 1;
      holeGlide_ = midi > at ? glideDur_ : -glideDur_;
      return kArtGlide;
    }
    // (a hard key, or a much harder one, is tongued; not where the director has planned a slide into it and it can be
    // played: until 2026-12-20 such a slide was dropped for the tongue)
    if (!(zahfa > 0 && (can || canRun)) && (velocity >= kRetongue_ / hard || dv >= kDvTongue_)) return kArtTongueLegato;
    // A glide is a gesture: the new key pressed very softly while the old one
    // is held (ordinary legato varies by 30 in velocity: it must not glide).
    if (kGlide_ > 0 && (zahfa > 0 || (dv <= -kDvGlide_ && velocity <= kGlideVel_)) && prev != midi && std::abs(midi - prev) <= kGlideSpan) {
      // (A pan flute's glide is a run: the jet slides over the pipes between, each sounding briefly;
      // the player plays it, src/player.cc. PJ_PAN_RUNS=0: a plain slur, as before 2026-12-03.)
      if (pipes && kRuns && std::abs(midi - prev) >= 3) {
        runFrom_ = prev;
        return kArtSlur;
      }
      if (can) {
        glideFrom_ = at;
        glideT_ = 0;
        glideEar_ = earCorr_;
        const double soft = std::clamp((-dv - kDvGlide_) / 40, 0.0, 1.0);
        // (its way from the pitch sounding: a glide begun inside another went by the old one's goal until 2026-12-20)
        glideDur_ = kGlide_ * (0.06 + 0.025 * std::fabs(midi - at)) * (1 + soft);
        glideCurve_ = 1;
        if (zahfa > 0) {
          glideDur_ = kGlide_ * zahfa;
          glideCurve_ = midi > at ? 1.7 : 0.8;
        }
        holeGlide_ = midi > at ? glideDur_ : -glideDur_;
        return kArtGlide;
      }
    }
    return kArtSlur;
  }
  if (blowing_ || now_ - lastOffAt_ < kDetache_) return velocity > 90 / hard ? kArtTu : kArtDu;
  // (A harder attack lowers both limits: the accent's, and the breath's, under which the note starts without the tongue.
  // Until 2026-12-20 it raised the breath's, so an accent cue from the director, up to 1.9, took the tongue away from
  // velocities 35 .. 47. A softer one leaves it at 35.)
  if (velocity < breathBelow()) return kArtBreath;
  if (velocity > 90 / hard) return kArtAccent;
  return kArtTu;
}

void Performer::released(double ago) {
  lastOffAt_ = now_ - ago;
  if (lastOffAt_ - lastOnAt_ < kStaccato_) {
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
  const int a = int(glideFrom_);
  const double u = glideFrom_ - a;
  double from = std::log(coverAt(a, dyn));
  if (u > 0) from += u * (std::log(coverAt(a + 1, dyn)) - from);
  return std::exp((1 - glideMix()) * (from - std::log(coverAt(note, dyn))));
}

double Performer::coverAt(int note, double dyn) const {
  // (A brass note's lips where the calibration centred them in tune, tenth by tenth of the
  // dynamics, between them log-linear, beyond the last reached that one's: the brass section's
  // players, lipCurve_, since 2026-12-05; the soloists: PJ_BRASS_LIPCURVE=1, a trial of 2026-12-03 (off: the line from mezzo-forte to the loudest). On, the trumpet, trombone and
  // tuba keep within +-2 c from v40 to v110 where the line went +5..+13, but the horn's held F#4
  // and A4 at 0.9 waver 21-29 c, the trombone's repeats spread 1.3 dB, the pop section's balance
  // falls to +3.2 dB: not yet. Those three were not written down for the line: measure both before deciding. A note
  // whose calibration has no middle point plays the line, on or off.)
  static const double kCurve = knob("PJ_BRASS_LIPCURVE", -1);  // (1 or 0: the curve or the line for every player; unset: the player's own, lipCurve_)
  static_assert(Calibration::kCurve == 11, "the lip curve's middle point, index 5, dynamics 0.5, is the anchor below");
  note = std::clamp(note, 0, 127);  // (both ways below read 128-key tables)
  if (!std::isfinite(dyn)) dyn = 0.5;
  if ((kCurve > 0 || (kCurve < 0 && lipCurve_)) && std::isfinite(coverCurve[note][5]) && coverCurve[note][5] > 0) {
    const float* c = coverCurve[note];
    const double x = std::clamp(dyn, 0.0, 1.0) * (Calibration::kCurve - 1);
    int a = std::clamp(int(x), 0, Calibration::kCurve - 1);
    int b = std::clamp(a + 1, 0, Calibration::kCurve - 1);
    auto valid = [&](int idx) { return std::isfinite(c[idx]) && c[idx] > 0; };
    while (a > 0 && !valid(a)) --a;
    while (b < Calibration::kCurve - 1 && !valid(b)) ++b;
    if (!valid(a)) a = b;  // (under the softest reached: it. The middle one is there, so one side always is)
    if (!valid(b)) b = a;  // (over the loudest)
    if (!valid(a)) return 1.0;
    if (x <= a || a == b) return c[a];
    if (x >= b) return c[b];
    return std::exp(std::log(c[a]) + (std::log(c[b]) - std::log(c[a])) * (x - a) / (b - a));
  }
  // (the soft end at the note's own softest; the loud one at kCalDynHi for every note: the calibration puts coverHi on
  // the line through it, src/calibrate.cc, also where the note's loudest, dynHi, is under it)
  const double lo = std::isfinite(dynLo[note]) ? std::max(0.15, dynLo[note]) : 0.15;
  auto posTrim = [](double v) { return std::isfinite(v) && v > 0 ? v : 1.0; };
  const double cl = std::log(posTrim(coverLoTrim[note])), cm = std::log(posTrim(coverTrim[note])),
               ch = std::log(posTrim(coverHiTrim[note]));
  const double ct = dyn < 0.5 ? cl + (cm - cl) * std::clamp((dyn - lo) / std::max(1e-3, 0.5 - lo), 0.0, 1.0)
                              : cm + (ch - cm) * std::min(1.0, (dyn - 0.5) / (kCalDynHi - 0.5));
  return std::exp(ct);
}

// The pitch of the note, from a band-pass around it: each upward zero crossing
// gives one period; the control follows the error (the lips move slowly, like
// an ear correcting, so a fast trill is barely touched and a held note settles).
void Performer::listen(const float* x, int m, double& corr, double cents, double clock, double slope,
                       double tau, double dead, double range) {
  if (note_ < 0 || m <= 0 || !x || fs_ <= 0 || !std::isfinite(cents) || !std::isfinite(clock) ||
      !std::isfinite(slope) || slope == 0 || !std::isfinite(tau) || tau <= 0 ||
      !std::isfinite(dead) || dead < 0 || !std::isfinite(range) || range < 0)
    return;
  const double f0 = inst_.droneLo >= 0 ? tunedHz(note_) : blownHz(note_);
  const double ft = f0 * std::exp2(cents / 1200);  // where the ear wants it
  if (!std::isfinite(ft) || !(ft > 0) || ft >= 0.5 * fs_) return;
  const double w = 2 * kPi * ft / fs_;
  const double r = std::exp(-kPi * ft / (3 * fs_));  // Q 3
  const double a1 = 2 * r * std::cos(w), a2 = -r * r;
  const double origCorr = std::isfinite(corr) ? corr : 0.0;
  if (!std::isfinite(corr)) corr = 0.0;
  if (clock * fs_ <= m + 0.5) resetEar();  // (a note or post-glide ear begun: half-sample tolerance for 36/72 kHz FP rounding)
  // (heardAge_ is already advanced each block by Performer::tick(dt); do not double-increment here.)
  bool fault = false;
  for (int k = 0; k < m; ++k) {
    if (!std::isfinite(x[k])) { fault = true; break; }
    const double y = (1 - r) * x[k] + a1 * bp1_ + a2 * bp2_;
    if (!std::isfinite(y)) { fault = true; break; }
    bp2_ = bp1_;
    bp1_ = y;
    const double t = clock * fs_ - m + k;  // samples on the note
    if (prevBp_ < 0 && y >= 0) {
      const double tc = t - 1 + prevBp_ / (prevBp_ - y);
      if (lastCross_ >= 0 && tc > 0.02 * fs_) {  // past the note's own start
        const double f = fs_ / (tc - lastCross_);
        if (f > ft / 1.3 && f < ft * 1.3) {
          double err = 1200 * std::log2(f / ft);
          if (std::isfinite(err) && std::fabs(err) <= range) {
            heard_ = err;
            heardAge_ = 0;
            err = err > dead ? err - dead : err < -dead ? err + dead : 0;
            const double next = corr - err / slope * (1 / f) / tau;
            corr = std::isfinite(next) ? std::clamp(next, -0.4, 0.4) : 0.0;
          }
        }
      }
      lastCross_ = tc;
    }
    prevBp_ = y;
  }
  // (a NaN or Inf heard, the model's own reset after it: the ear begins anew, not deaf for good)
  if (fault || !std::isfinite(bp1_) || !std::isfinite(bp2_) || !std::isfinite(prevBp_) || !std::isfinite(corr) ||
      !std::isfinite(heard_) || !std::isfinite(lastCross_)) {
    resetEar();
    heard_ = 0;
    corr = fault ? origCorr : 0.0;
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
void Performer::projectOn(std::uint64_t seed, double reach) {
  constexpr double deg = kPi / 180;
  project_ = true;
  projReach_ = reach * std::clamp(knob("PJ_AIM", 1), 0.0, 3.0);
  projRng_.reseed(seed);
  projSeed_ = seed;
  projDrift_ = 2 * kPi * projRng_.unit();
  // (from rest, whatever was played before)
  projSideTo_ = projEnding_ = 0;
  projDown_[0] = projDown_[1] = std::clamp(5 * deg * leadProject(), -20 * deg, 25 * deg);
  projSideS_[0] = projSideS_[1] = 0;
  projPosed_[0] = projPosed_[1] = -1;
  projRest_ = 1e9;
  projNote_ = -1;
  projCueSeq_ = cueSeq_;
}

void Performer::project(const float* out, int n) {
  if (n <= 0 || tube_.beamBands() <= 0 || (!tube_.beamAtOut() && !(fs_ > 0))) return;
  // (a bell beamed and posed but not turned by the phrases, fed at the output's rate: the resampled tuba's, its bell up,
  // src/midifile.cc; before 2026-12-06 such a beam's bands were never fed, nobody's but the turned leads')
  if (lap_) {
    double e = 0;
    for (int i = 0; i < n; ++i) e += double(out[i]) * out[i];
    const LapPose& p = lap_->step(n / (tube_.beamAtOut() ? 48000.0 : fs_), e / n, cued_ && cue_.v[kCuePhraseStart] > 0.5f, cued_ && cue_.v[kCuePhraseEnd] > 0.5f);
    if (std::fabs(p.side - lapSet_.side) + std::fabs(p.ahead - lapSet_.ahead) + std::fabs(p.lift - lapSet_.lift) > 0.0005 ||
        std::fabs(p.turn - lapSet_.turn) + std::fabs(p.bow - lapSet_.bow) > 0.0025) {
      lapSet_ = p;
      const double at[3] = {p.side, p.ahead, p.lift};
      tube_.setBellPose(lapRest_ + p.bow, p.turn, at);
    }
    tube_.feedBeam(out, n);
    return;
  }
  if (!project_) {
    if (tube_.beamAtOut()) tube_.feedBeam(out, n);
    return;
  }
  const double kScale = leadProject();
  constexpr double deg = kPi / 180;
  const double dt = n / (tube_.beamAtOut() ? 48000.0 : fs_);  // (fed at the output's rate: a resampled model)
  if (!std::isfinite(dt) || dt <= 0) return;
  const bool on = projectSounding();
  const bool cueStart = cued_ && cue_.v[kCuePhraseStart] > 0.5f;
  // (a note from silence: a new phrase after a rest, or the director's start, which a note slurred or tongued on the
  // moving air has too — tracked via cueSeq_ so players overriding projectSounding() without articulate() still trigger)
  if (on && (projNote_ < 0 || (cueStart && (lastOnAt_ != projOnAt_ || cueSeq_ != projCueSeq_)))) {
    const bool start = projRest_ >= 0.3 - 1e-6 || cueStart;  // (a rest of just 0.3 s the same in blocks of any size)
    if (start) {
      const double away = (4 + 10 * projRng_.unit()) * deg;
      const double sideNow = projSideTo_ == 0 ? (projRng_.unit() < 0.5 ? 1 : -1) : (projSideTo_ > 0 ? 1 : -1);
      projSideTo_ = (projSideTo_ == 0 ? sideNow : (projRng_.unit() < 0.75 ? -sideNow : sideNow)) * away;
      projEnding_ = 0;  // (the last phrase's bow: not this one's, a phrase of one note ended already bowed)
    }
  }
  projNote_ = on ? std::max(note_, 0) : -1;
  projOnAt_ = lastOnAt_;
  projCueSeq_ = cueSeq_;
  if (on) projRest_ = 0;
  else projRest_ += dt;
  double down = 5 * deg, side = 0.4 * projSideTo_;  // (between phrases: resting a little low, nearer the middle)
  if (on || projRest_ < 1.0) {
    const double rawLoud = dyn_ + breathCtl_;
    const double loud = std::isfinite(rawLoud) ? std::clamp(rawLoud, 0.0, 1.0) : 0.5;
    const double rawAcc = cued_ ? double(cue_.v[kCueAccent]) : 0.0;
    const double accent = std::isfinite(rawAcc) ? std::max(0.0, rawAcc) : 0.0;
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
  }
  const bool held = !on && projRest_ < 1.0;  // (a short rest: held where it was)
  // (not wrapped at 2 pi: sin(1.3 x) below does not repeat there, and the pose stepped a degree every 10 s)
  projDrift_ += dt * 2 * kPi * 0.1;
  down += 1.0 * deg * std::sin(1.3 * projDrift_);
  side += 2.0 * deg * std::sin(projDrift_);
  down = std::isfinite(down) ? std::clamp(kScale * down, -20 * deg, 25 * deg) : 0.0;
  side = std::isfinite(side) ? std::clamp(kScale * side, -20 * deg, 20 * deg) : 0.0;
  if (held) {
    down = std::isfinite(projDown_[0]) ? projDown_[0] : 0.0;  // (as posed: scaled and drifting already)
    side = std::isfinite(projSideS_[0]) ? projSideS_[0] : 0.0;
  }
  if (!std::isfinite(projDown_[0])) projDown_[0] = down;
  if (!std::isfinite(projDown_[1])) projDown_[1] = down;
  if (!std::isfinite(projSideS_[0])) projSideS_[0] = side;
  if (!std::isfinite(projSideS_[1])) projSideS_[1] = side;
  const double a = 1 - std::exp(-dt / 0.35), b = 1 - std::exp(-dt / 0.8);
  projDown_[0] += a * (down - projDown_[0]);
  projDown_[1] += a * (projDown_[0] - projDown_[1]);
  projSideS_[0] += b * (side - projSideS_[0]);
  projSideS_[1] += b * (projSideS_[0] - projSideS_[1]);
  if (std::isfinite(projDown_[1]) && std::isfinite(projSideS_[1]) &&
      (std::abs(projDown_[1] - projPosed_[0]) > 0.15 * deg || std::abs(projSideS_[1] - projPosed_[1]) > 0.15 * deg)) {
    projPosed_[0] = projDown_[1];
    projPosed_[1] = projSideS_[1];
    // (the body leans the way it turns, and a little towards the listener as it bows)
    const double lean = projReach_ / (14 * deg), at[3] = {lean * projSideS_[1], 0.4 * lean * (projDown_[1] - 5 * deg), 0};
    tube_.setBellPose(projDown_[1], projSideS_[1], projReach_ > 0 ? at : nullptr);
    static const bool kLog = knob("PJ_PROJECT_LOG", 0) > 0;
    if (kLog)
      std::fprintf(stderr, "  (project %s %012llx note %d %.3f: down %+.1f, side %+.1f degrees%s)\n", inst_.name, static_cast<unsigned long long>(projSeed_ & 0xffffffffffffull), note_, now_,
                   projDown_[1] / deg, projSideS_[1] / deg, on ? "" : ", resting");
  }
  tube_.feedBeam(out, n);
}

}  // namespace pajupilli
