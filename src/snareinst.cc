#include "snareinst.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "band.h"
#include "drumkit.h"
#include "knob.h"
#include "rideplan.h"
#include "songclock.h"
#include "vmath.h"

namespace pajupilli {

namespace {
constexpr double kPi = 3.14159265358979323846;
}

bool brushSnare(const Instrument& inst) { return std::strcmp(inst.name, "brush-snare") == 0; }

SnareModel::SnareModel(const Instrument& inst) : Tube(inst), snare_(inst.fs) {
  // (The sideways parts add to what the listener gets, about as much power again at 1: the whole
  // down by that, so the drum stays as loud as it was set against the other kits.)
  const double a = knob("PJ_SNARE_AIM", 0.65);
  aim_ = a > 0;
  trim_ = float(1 / std::sqrt(1 + 0.95 * a * a));
}

void SnareModel::resetAir() {
  Tube::resetAir();
  snare_.reset();
  side_.clear();
  for (auto& d : dip_) d.clear();
}

float SnareModel::sample() {
  // (The microphones' pressure, Pa at half a metre over the head: a firm
  // tap peaks near 2 Pa.)
  static const float g0 = float(knob("PJ_SNARE_OUT", 1.0 / 8));
  const float g = g0 * trim_;
  last_ = g * snare_.sample();
  if (side_.size() > 1 << 15) side_.clear();  // (nobody takes it: no room)
  side_.push_back(g * float(outScale()) * snare_.side());
  if (aim_)
    for (int k = 0; k < 2; ++k) {
      if (dip_[k].size() > 4096) dip_[k].clear();  // (nobody takes them: no room)
      dip_[k].push_back(g * float(outScale()) * snare_.dipole(k));
    }
  return finish(last_);
}

// The brush's slaps a little softer (the author, 2026-11-27: "snare slaps could be 1.5 db lower in volume"): the
// slap stroke (key 39), the flat stroke of the brushing and the swirl's own slaps land PJ_SNARE_SLAP_DB (-1.5)
// slower.
static double slapGain() {
  static const double g = std::pow(10.0, 0.8 * knob("PJ_SNARE_SLAP_DB", -1.5) / 20);  // (the sound falls 1.25 dB for each dB of speed)
  return g;
}

SnarePlayer::SnarePlayer(SnareModel& m) : Performer(m), m_(m) {
  held_ = knob("PJ_SNARE_HELD", 0.42);     // the loudness of the swirl asked for (key 40) (x)
  vary_ = knob("PJ_SNARE_VARY", 1.0);      // how much one round differs from the next (0: all alike)
  swoosh_ = knob("PJ_SNARE_SWOOSH", 0.28);  // the circling hands' loudness (x; with PJ_SNARE_LIE 0 their weight on the head)
  // (less of the drum under the sweep, the author 2026-11-28: "there could be less low frequency sound, less
  // membrane sound from the swoosh, perhaps -3 db membrane": a lying, drawn brush passes PJ_SNARE_SWOOSH_HEAD_DB
  // (-6, was -2; -3 first, then "it feels good at -3 db, perhaps could be brought back 1 db") of its press on to the head; a
  // stroke all of it)
  {
    const double g = std::pow(10.0, knob("PJ_SNARE_SWOOSH_HEAD_DB", -6) / 20);
    // (higher, 2026-11-29: the author, "woosh snare could have perhaps higher tune". The swirl's
    // energy lay on the membrane (0.3-0.8 kHz 2 dB over 2-6 kHz, 0.8-2 kHz too) and little
    // above 6 kHz, where records' brushes have nearly as much as in 2-6: the wires' contact twice as stiff and the grain 0.10 mm, not 0.18
    // (PJ_SNARE_SWOOSH_STIFF, _GRAIN, mm), while the brush lies and is drawn; a stroke as it was.
    // The membrane's share from -2 to -6 dB with it, the swirl's loudness kept)
    const double st = knob("PJ_SNARE_SWOOSH_STIFF", 2), gr = knob("PJ_SNARE_SWOOSH_GRAIN", 0.10) * 1e-3 / knob("PJ_BRUSH_GRAIN", 0.18e-3);
    for (int h = 0; h < 2; ++h) {
      m_.snare().hand(h).setRestHead(g);
      m_.snare().hand(h).setRestGrain(st, gr);
    }
    // (the swoosh's level, PJ_SNARE_SWOOSH_DB: the owner 2026-12-11, "the jazz swoosh is 2 db too loud"; all of the lying,
    // drawn brush's sound, the head's and the wire ends' hiss, the strokes as they were. Not by a lighter hand: the swirl
    // falls 2.0 dB at 120 a minute but 3.0 at 170 for the same weight, its grain changing with it. The head answers the brush
    // back, so the gain is not the level: -2.5 dB of it is -2.0 heard (swirl alone at 80 / 120 / 170 a minute: -1.9 / -2.1 / -2.0))
    // (the brush lying at 15 degrees, PJ_SNARE_LIE_DEG, src/brush.cc: its far ends together on the head. The owner 2026-12-12 first
    // "can be 20 degrees" (the swirl alone 1.0 / 1.25 / 1.6 dB louder at 80 / 120 / 170 a minute, -1.3 dB taken back), then "let's go
    // to 15 degrees from the long guide" (its 10-15): +2.1 / +2.6 / +2.9 dB, PJ_SNARE_LIE_DB -3.2 taking it back (the head answers the brush: the
    // gain is not the level), the swirl alone -0.6 / 0.0 / +0.5 dB against the pressed, circled swirl of 2026-12-11)
    const double lieDeg = knob("PJ_SNARE_LIE_DEG", 15);
    for (int h = 0; h < 2; ++h) m_.snare().hand(h).setLie(lieDeg);
    const double out = std::pow(10.0, (knob("PJ_SNARE_SWOOSH_DB", -2.5) + (lieDeg > 0 ? knob("PJ_SNARE_LIE_DB", -3.2) : 0.0)) / 20);
    swooshOut_ = out;
    for (int h = 0; h < 2; ++h) m_.snare().hand(h).setRestSound(out);
  }
  // (two hits a turn, below: each pull x PJ_SNARE_PULL2GAIN (1.75, 0.8 -> 1.4), the narrower pulls' swell twice a turn
  // within 4 dB of the one pull's once a turn (the swirl alone at 80: 0.68 Hz 0 dB with one pull; 1.35 Hz -9 dB at x 1, -4 at
  // x 1.75, -2 at x 2.5), the once-a-turn swell gone (-18 dB), the level +0.1 dB)
  // The pull: the hand this much faster at its middle (1: twice as fast),
  // over a part of the circle `pullWide_` wide (rad), at pullAt_ of the turn.
  pull_ = knob("PJ_SNARE_PULL", 0.8) * (knob("PJ_SNARE_PULL2", 1) > 0 ? knob("PJ_SNARE_PULL2GAIN", 1.75) : 1.0);
  pullWide_ = knob("PJ_SNARE_PULLWIDE", 1.0);
  pullAt_ = 0.75;
  pulse_ = 60 / knob("PJ_SNARE_BPM", 120);
  // The hand's pace round the circle, and the time it has taken to each place.
  {
    const double skew = std::clamp(knob("PJ_SNARE_SKEW", 1), 0.0, 2.0);
    // (two hits a turn, the owner 2026-12-11: "the brushes should hit on two places of the circular jazz swoosh roughly 180
    // degrees of in phase": a second pull PJ_SNARE_PULL2AT of a turn after the first (0.5), PJ_SNARE_PULL2 as strong (1; 0:
    // one pull, as before), both PJ_SNARE_PULL2WIDE as wide (0.7), so that the hand still eases between them)
    static const double kPull2 = knob("PJ_SNARE_PULL2", 1), kPull2At = knob("PJ_SNARE_PULL2AT", 0.5);
    // (and by the circle, the owner's pasted notes 2026-12-12: "you typically play two or four slaps per full circle, rather
    // than just one"; a ballad's circle a bar, two on 2 and 4; medium and up a circle in two beats, on 2 and 4; a waltz's a bar,
    // one on 2; "accelerating the sweep slightly right before beats 2 and 4". Set 0: one pull, as before 2026-12-11; 1: two
    // alike; 2: two beats' circle, its pull on 1 and 3 PJ_SNARE_PULL13 (0.4) of the one on 2 and 4)
    static const double k13 = knob("PJ_SNARE_PULL13", 0.4);
    const double gain2 = knob("PJ_SNARE_PULL2GAIN", 1.75);
    for (int set = 0; set < 3; ++set) {
      const bool two = set > 0 && kPull2 > 0;
      const double amp = two ? pull_ : pull_ / (kPull2 > 0 ? gain2 : 1.0), second = set == 2 ? k13 * kPull2 : kPull2;
      const double wide = two ? pullWide_ * knob("PJ_SNARE_PULL2WIDE", 0.7) : pullWide_;
      double t = 0;
      for (int i = 0; i < kWarp; ++i) {
        setW_[set][i] = 1;
        for (int q = 0; q < (two ? 2 : 1); ++q) {
          double d = 2 * kPi * ((i + 0.5) / kWarp - pullAt_ - (q ? kPull2At : 0.0));
          d -= 2 * kPi * std::floor(d / (2 * kPi) + 0.5);
          // (the hand gathers speed into the beat and lets go behind it, PJ_SNARE_SKEW; 0: alike on both sides)
          const double w = wide * (d < 0 ? 1 + 0.25 * skew : 1 - 0.4 * skew);
          setW_[set][i] += (q ? second : 1.0) * amp * std::exp(-d * d / (2 * w * w));
        }
        setT_[set][i] = t;
        t += 1 / setW_[set][i] / kWarp;
      }
      for (int i = 0; i < kWarp; ++i) setT_[set][i] /= t;  // (so that a turn takes its time whatever the pull)
      setNorm_[set] = amp;
      double sb = 0, s1 = 0;  // (the pull's mean over the turn's time: the hand's press, held, PJ_SNARE_LIE)
      for (int i = 0; i < kWarp; ++i) { sb += (setW_[set][i] - 1) / setW_[set][i]; s1 += 1 / setW_[set][i]; }
      setBump_[set] = sb / s1;
    }
    useWarp(kPull2 > 0 ? 1 : 0);
  }
  // The strainer. The owner 2026-12-12: "some drummes remove snare wires from the snare drum when they play with brushes --
  // 'this improves articulation'". The brushed snare's wires off in a jazz trio (pianos, the upright, the drums alone), where
  // each stroke and the swirl's grain are heard bare; on with more players, whose sound they help fill. PJ_SNARE_BRUSH_WIRES
  // -1 so; 0 always off; 1 always on.
  {
    const int w = int(knob("PJ_SNARE_BRUSH_WIRES", -1));
    const bool off = w == 0 || (w < 0 && jazzTrioFile());
    if (off) m_.snare().setWires(false);
    if (off && w < 0) {
      static bool said = false;
      if (!said) { said = true; std::fprintf(stderr, "  (a jazz trio: the brushed snare's wires off)\n"); }
    }
  }
  sweeps_ = knob("PJ_SNARE_TAPSWEEP", 1) > 0;
  meat_ = knob("PJ_SNARE_MEAT", 1.0);            // the quarter-note strokes this much harder while brushing (dB)
  flatShare_ = knob("PJ_SNARE_FLAT", 0.22);      // the share of them that land flatter: a fuller slap
  flatHard_ = knob("PJ_SNARE_FLATHARD", 0.8);    // ... the hand that much slower for those (landing flat is louder by itself)
  tapSwoosh_ = knob("PJ_SNARE_TAPSWOOSH", 0.7);  // how much of a sweep a quarter-note stroke is while brushing (0: a plain tap-sweep)  // a tap is drawn on across the head
  loop_ = knob("PJ_SNARE_LOOP", 1) > 0;  // the left hand circles of its own accord between brush strokes
}

double SnarePlayer::ur() { return rng_.unit(); }

// A stroke not drawn on across the head: the owner 2026-12-12, "when you hit the drum with a brush, you want the brush to naturally
// rebound from the membrane about 2 cm up", "it doesn't need to be hit hard but can be a bit of a whipping motion but still
// gentle". PJ_SNARE_FLICK 1: a flick (Brush::flick): the hand follows through only PJ_SNARE_FLICK_FOLLOW (0.4) of what it pressed on
// before, does not stay, and the brush bounces up PJ_SNARE_REBOUND m (0.02); PJ_SNARE_FLICK_GAIN on the speed keeps each stroke
// as loud as before (the hand's press is gone, the head rings freer). 0: struck, pressed on and held, as before.
void SnarePlayer::hit(Brush& b, double speed, double spread, double follow, double dwell) {
  static const bool kFlick = knob("PJ_SNARE_FLICK", 1) > 0;
  static const double kFollow = knob("PJ_SNARE_FLICK_FOLLOW", 0.4), kRebound = knob("PJ_SNARE_REBOUND", 0.02), kGain = knob("PJ_SNARE_FLICK_GAIN", 1);
  if (!kFlick) { b.strike(speed, spread, follow, dwell); return; }
  b.flick(speed * kGain, spread, follow * kFollow, kRebound);
}

// (the circles, PJ_SNARE_CIRCLES 1: a waltz's bar one pull, on 2; two beats a strong pull and a light one; a bar, a beat or less
// two alike (a beat's: approved on goodbait, 2026-12-12, "this sounds better"). 0: two alike always, as 2026-12-11)
bool snareCircles() {
  static const bool k = knob("PJ_SNARE_CIRCLES", 1) > 0;
  return k;
}
int SnarePlayer::warpFor(double turnBeats) const {
  static const bool kTwo = knob("PJ_SNARE_PULL2", 1) > 0;
  if (!kTwo) return 0;
  if (!snareCircles() || turnBeats <= 1.01) return 1;
  if (turnBeats < 2.6) return 2;
  return std::fabs(turnBeats - 3) < 0.3 ? 0 : 1;
}

// The drummer's own strokes (not the file's) on the file's scale: a stroke of velocity `v` as a file's slap would be played (the drums'
// calibration, drumkit.h), between its steps.
static double ownSpeed(double v, double dyn) {
  static const bool kOwn = knob("PJ_SNARE_OWNCAL", 1) > 0;
  v = std::clamp(v, 1.0, 126.0);
  const int i = int(v);
  if (!kOwn) return SnarePlayer::strokeSpeed(i, dyn);
  const double a = SnarePlayer::strokeSpeed(drumVelocity(39, Kit::kBrush, i), dyn), b = SnarePlayer::strokeSpeed(drumVelocity(39, Kit::kBrush, i + 1), dyn);
  return a + (v - i) * (b - a);
}

double SnarePlayer::strokeSpeed(int velocity, double dynamics) {
  const double v = std::clamp(velocity, 1, 127) / 127.0;
  return (0.12 + 2.6 * std::pow(v, 1.5)) * (0.7 + 0.6 * std::clamp(dynamics, 0.0, 1.0));
}

void SnarePlayer::noteOn(int midi, int velocity) {
  if (midi == 42) { rhAway_ = true; return; }  // (the right hand gone to a cymbal, to swirl there)
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  Snare& s = m_.snare();
  s.wake();
  const double R = s.batter().radius();
  if (midi == 40) {  // the swirl: the left hand
    swirl_ = true;
    load_ = 0.15 + 1.1 * fastPow(std::clamp(velocity, 1, 127) / 127.0, 1.3);
    if (!brushing_) ownLoad_ = held_ * load_, weight_ = 0;  // (and the brushing goes on when the key is let go)
    brushing_ = true;
    return;
  }
  static const double kSoftOn = std::pow(10.0, knob("PJ_SNARE_UNDER_DB", -6) / 20), kOff = std::pow(10.0, knob("PJ_SNARE_UNDER_OFF_DB", -4) / 20);
  double kSoft = kSoftOn;  // (off 2 and 4, so much further back: _OFF_DB)
  if (lifted_) {
    const SongClock& ck = SongClock::get();
    const double b = ck.beat - ck.lateNow() / std::max(ck.beatLen, 0.1);
    const long at = std::lround(b);
    if (std::fabs(b - at) > 0.2 || (at % std::max(1L, std::lround(ck.beatsPerBar))) % 2 != 1) kSoft *= kOff;
  }
   // (under the ride, the left hand lifted: so much softer, and not drawn on)
  if (midi == 37) {  // the cross-stick: no brush stroke, and the left hand is not circling
    s.crossStick((lifted_ ? kSoft : 1.0) * (0.3 + 2.7 * fastPow(std::clamp(velocity, 1, 127) / 127.0, 1.4)));
    sinceTap_ = 100;  // (that hand holds the stick)
    static const bool kXstickStop = knob("PJ_SNARE_XSTICK_STOP", 1) > 0;
    if (kXstickStop) { brushing_ = false; swirl_ = false; }
    return;
  }
  if (midi == 43) {  // held alternating brush roll (GS 25 / XG 29; PJ_BRUSH_EXTRAS=1)
    rolling_ = true;
    rhT_ = -1;  // (a stroke still being drawn on is over: the hand is the roll's)
    rollVel_ = velocity;
    rollTimer_ = 0;
    rollHand_ = 1;
    brushing_ = true;
    sinceTap_ = 0;
    return;
  }
  if (midi == 44) {  // open rim-edge brush accent (XG 34; PJ_BRUSH_EXTRAS=1, keeps left-hand swirl intact)
    const double vel = std::clamp(velocity, 1, 127) / 127.0;
    const double rRim = (0.76 + 0.04 * (extraRng_.unit() - 0.5)) * R;
    const double thRim = -0.55 + 0.25 * (extraRng_.unit() - 0.5);
    Brush& bh = s.hand(1);
    bh.jump(rRim * std::cos(thRim), rRim * std::sin(thRim), 1.2 + 0.2 * (extraRng_.unit() - 0.5));
    const double vRim = strokeSpeed(velocity, dyn_) * (lifted_ ? fastPow(kSoft, 0.8) : 1.0);
    hit(bh, vRim * 1.1 * slapGain(), 1.0e-3, 1.8e-3, 0.025);
    s.crossStick((lifted_ ? kSoft : 1.0) * 0.38 * (0.3 + 2.7 * fastPow(vel, 1.4)));
    rhT_ = -1;
    sinceTap_ = 0;
    brushing_ = true;
    return;
  }
  // How far apart the strokes come (the middle of the last few gaps): the
  // left hand's swoosh fills each gap. Its weight follows the strokes'.
  if (sinceTap_ > 0.06 && sinceTap_ < 2.0) {
    gaps_[nGaps_++ % 4] = sinceTap_;
    const int n = std::clamp(nGaps_, 1, 4);
    double g[4] = {gaps_[0], gaps_[1], gaps_[2], gaps_[3]};
    for (int i = 1; i < n; ++i)  // (in order)
      for (int j = i; j > 0 && g[j] < g[j - 1]; --j) std::swap(g[j], g[j - 1]);
    gap_ = n >= 3 ? g[n / 2] : g[n - 1];
  } else if (sinceTap_ >= 2.0) {
    nGaps_ = 0;
  }
  // The pulse heard in the strokes (when no song gives the beat): a gap is
  // a beat, or two thirds, a half, a third of one, or two; it moves the
  // pulse only if one of those readings is near what the pulse already is.
  // It takes six strokes in a row that fit nowhere to start afresh, so it
  // does not jump to double or half.
  if (sinceTap_ > 0.06 && sinceTap_ < 2.5) {
    if (pulse_ <= 0 || misses_ >= 6) {
      pulse_ = sinceTap_;
      while (pulse_ < 0.35) pulse_ *= 2;
      while (pulse_ > 1.0) pulse_ /= 2;
      misses_ = 0;
      turnBeats_ = 0;
    } else {
      double best = 1e9, c = 0;
      for (double m : {1.0, 1.5, 2.0, 3.0, 0.5}) {
        const double d = std::fabs(std::log(sinceTap_ * m / pulse_));
        if (d < best) { best = d; c = sinceTap_ * m; }
      }
      if (best < 0.14) { pulse_ += 0.2 * (c - pulse_); misses_ = 0; }
      else ++misses_;
    }
  }
  sinceTap_ = 0;
  brushing_ = true;
  const double w = 0.12 + 0.75 * fastPow(std::clamp(velocity, 1, 127) / 127.0, 1.3);
  ownLoad_ = nGaps_ == 0 ? w : ownLoad_ + 0.3 * (w - ownLoad_);
  // A stroke of the right hand: on its own side of the head, where the
  // brightness knob puts it (the middle .. towards the edge), each one a
  // little elsewhere.
  Brush& b = s.hand(1);
  double r = (0.25 + 0.3 * std::clamp(brightness_ - 0.3, 0.0, 2.2) / 2.2) * R;
  if (midi == 36) r = 0.08 * R;
  if (midi == 41) r = 0.72 * R;
  r += 0.04 * R * (ur() - 0.5);
  const double th = -0.6 + 0.25 * (ur() - 0.5);
  rhAng_ = 1.2 + 0.2 * (ur() - 0.5);
  b.jump(r * std::cos(th), r * std::sin(th), rhAng_);
  const double v = strokeSpeed(velocity, dyn_) * (lifted_ ? fastPow(kSoft, 0.8) : 1.0), vel = std::clamp(velocity, 1, 127) / 127.0;
  if (midi == 39) {  // the slap: flat, snapped onto the head and off it, not drawn
    hit(b, v * slapGain(), 0.5e-3, 3e-3, 0.035);
    rhT_ = -1;
    return;
  }
  // The tap is the start of a sweep: the brush lands already moving sideways
  // and is drawn on across the head, slowing, for the first part of the gap
  // to the next stroke, then lifts: "t-shh". (Its own swoosh; the left
  // hand's follows it.)
  // While the brushing is on, a stroke with room after it (a quarter note,
  // not the quick notes of the swing) is more of a sweep still: it comes in
  // at a flatter slant (its wire ends arriving over a longer time), leans
  // on the head a little more, and is drawn further and for longer.
  const double room = std::clamp((gap_ / std::max(pulse_, 0.1) - 0.5) / 0.4, 0.0, 1.0);  // 0: half a beat or less .. 1: a beat
  const double sw = sweeps_ && !lifted_ ? tapSwoosh_ * (brushing_ ? 0.5 + 0.5 * room : 0.4) : 0;
  rhDur_ = sweeps_ && !lifted_ ? std::clamp((0.45 + 0.25 * sw) * gap_, 0.05, 0.50) * (0.9 + 0.2 * ur()) : 0;
  rhV0_ = 0.25 + 0.6 * vel + 0.2 * sw;
  rhX_ = r * std::cos(th); rhY_ = r * std::sin(th);
  const double dir = th + (ur() < 0.7 ? 1 : -1) * (1.3 + 0.5 * ur());  // across, mostly towards the drummer's left
  rhDx_ = std::cos(dir); rhDy_ = std::sin(dir);
  rhT_ = 0;
  // The quarter-note strokes of the brushing have some meat on them: a
  // little harder than written (meat_, dB). And now and then (never twice
  // running) one lands flatter: the fan nearly level with the head, so its
  // wire ends arrive together, nearer the middle of the head, a touch harder
  // still and let further in: a fuller slap with more of the drum in it.
  double hard = 1, spread = (2.5 + 1.5 * ur() + 1.2 * sw) * 1e-3, follow = (0.6 + 1.0 * vel + 0.3 * sw) * 1e-3;
  if (brushing_) hard = 1 + (fastPow(10.0, meat_ / 20) - 1) * room;
  const bool flat = !lifted_ && brushing_ && room > 0.5 && !lastFlat_ && ur() < flatShare_;
  lastFlat_ = flat;
  if (flat) {
    hard *= flatHard_ * slapGain();
    spread = (0.7 + 0.6 * ur()) * 1e-3;
    follow += 0.5e-3;
    rhX_ *= 0.65; rhY_ *= 0.65;
    b.jump(rhX_, rhY_, rhAng_);
  }
  // (drawn on: a sweep, the tip light on the head too: the owner 2026-12-12, "don't try to mute the sound by pressing into the
  // drum but keep brushes without much pressure on the tip": PJ_SNARE_FLICK_FOLLOW of the press)
  static const double kSweepFollow = knob("PJ_SNARE_FLICK", 1) > 0 ? knob("PJ_SNARE_FLICK_FOLLOW", 0.4) : 1.0;
  if (rhDur_ > 0) b.strike(v * (1 - 0.15 * sw) * hard, spread, follow * kSweepFollow, rhDur_);
  else hit(b, v * (1 - 0.15 * sw) * hard, spread, follow, 0.03);
}

void SnarePlayer::noteOff(int midi) {
  if (midi == 40) swirl_ = false;
  if (midi == 42) rhAway_ = false;
  if (midi == 43) rolling_ = false;
}

void SnarePlayer::control(double dt) {
  sinceTap_ += dt;
  Snare& s = m_.snare();
  Brush &lh = s.hand(0), &rh = s.hand(1);
  const double R = s.batter().radius(), dynK = swoosh_ * (0.6 + 0.8 * std::clamp(dyn_, 0.0, 1.0));
  // Held alternating brush roll (GS 25 / XG 29 -> key 43; PJ_BRUSH_EXTRAS=1).
  if (rolling_) {
    rollTimer_ -= dt;
    if (rollTimer_ <= 0) {
      const double vel = std::clamp(rollVel_, 1, 127) / 127.0;
      rollTimer_ = (0.048 - 0.014 * vel) * (0.85 + 0.30 * extraRng_.unit());
      rollHand_ ^= 1;
      const double rr = (0.38 + 0.14 * extraRng_.unit()) * R;
      const double th = (rollHand_ ? -0.55 : 2.35) + 0.3 * (extraRng_.unit() - 0.5);
      Brush& bh = s.hand(rollHand_);
      bh.jump(rr * std::cos(th), rr * std::sin(th), rollHand_ ? 1.2 : 2.0);
      hit(bh, strokeSpeed(rollVel_, dyn_) * (0.65 + 0.20 * extraRng_.unit()), 1.4e-3, 0.8e-3, 0.015);
      sinceTap_ = 0;
    }
    return;
  }
  // The right hand's stroke, drawn on across the head.
  bool rhBusy = !rh.up() && rhT_ >= 0;
  if (rhT_ >= 0) {
    rhT_ += dt;
    if (rhT_ < rhDur_) {
      const double d = rhV0_ * (rhT_ - 0.35 * rhT_ * rhT_ / rhDur_);
      double x = rhX_ + rhDx_ * d, y = rhY_ + rhDy_ * d;
      const double rr = std::hypot(x, y);
      if (rr > 0.85 * R) { x *= 0.85 * R / rr; y *= 0.85 * R / rr; }
      rh.place(x, y, rhAng_);
    } else if (rh.up()) {
      rhT_ = -1;
      rhBusy = false;
    }
  }
  // (the swirl's decorations, its slaps, its taps, its flat sweeps, only where not much happens in the melody:
  // PJ_SNARE_ROOM, the most of SongClock::melody, 0.4; over 1: anywhere)
  static const double kRoom = knob("PJ_SNARE_ROOM", 0.4);
  // Both brushes on the head. Asked for (key 40 held), or of the drummer's
  // own accord: brush strokes are being played, so between them the head is
  // never left alone, and for a while after the last.
  bool asked = swirl_ || hold_;
  // Once begun (a brush stroke asks for it), the brushing goes on: through
  // bars with no stroke, for as long as the band plays. It stops for a
  // general pause or the song's end (alone, with no song to go by: after
  // twelve seconds without a stroke), and begins again with the next stroke.
  {
    const SongClock& c = SongClock::get();
    if (c.valid ? c.pause : sinceTap_ > 12) brushing_ = false;
    // (the ending: the brushes are off the head two bars before the final note, whatever was begun or is held;
    // the drummer decides this, also against the file)
    if (c.valid && c.now >= c.brushEnd) brushing_ = false, asked = false;
  }
  const bool own = loop_ && brushing_;
  if (!asked && !own) {
    swirlFor_ = 0;
    lh.rest(0);
    if (!rhBusy && !rh.up() && rhT_ < 0) rh.rest(0);
    // (under the ride the file's strokes are softer also while nothing is brushed: until 2026-12-20 as the last sweep left it)
    static const double kUnder = knob("PJ_SNARE_UNDER_RIDE", 0);
    const SongClock& c = SongClock::get();
    if (kUnder <= 0 && c.valid) {
      underSlow_ = 60 / std::max(c.beatLen, 0.05) < (underSlow_ ? 90 : 85);
      lifted_ = !underSlow_ && !c.brushedAt(c.beat) && c.rideAt(c.beat);
    } else {
      lifted_ = false;
    }
    return;
  }
  const bool time = own && sinceTap_ < 1.5 * gap_;  // strokes are coming
  // (The right hand on the ride or the hi-hat keeps the time: not on the head too, neither circling nor tapping. PJ_SNARE_HAND=0: as if it had three.)
  static const double kHand = knob("PJ_SNARE_HAND", 1);
  const bool handKept = kHand > 0 && SongClock::get().handNow();
  // A slow ballad's backbeat (the owner's notes, 2026-11-30; with the hands the other way round: the left sweeps, the right slaps): under 85 a minute, in
  // jazz, in four, the right hand free and the file's drummer not on the snare (none in the bar before this one nor in it; a swirl it holds two beats or more is the sweep): dry flat slaps
  // on 2 and 4, behind the beat (6 ms at 85 a minute, 22 at 55 and under), against a sweep of two beats a round, constant in weight and volume. Where
  // little happens in the melody, between them a feather-light tap on the swung "and" of 2 and of 4 (a fifth of a slap), and at the end of every second four bars,
  // half the times, a firmer one on the last "and" into the next. Under a busy melody, a singer or a bass solo the slaps alone, 4 to 6 dB softer.
  // Decided by the bar. PJ_SNARE_BALLAD (1; 0: none), _VEL (a slap, on the file's scale), _GHOST, _LAY (its lag, x).
  {
    static const double kBallad = knob("PJ_SNARE_BALLAD", 1), kVel = knob("PJ_SNARE_BALLAD_VEL", 84), kGhost = knob("PJ_SNARE_BALLAD_GHOST", 0.2),
                        kLay = knob("PJ_SNARE_BALLAD_LAY", 1);
    const SongClock& ck = SongClock::get();
    const double bl = std::max(ck.beatLen, 0.1), bpm = 60 / bl;
    const double lay = kLay * 1e-3 * (6 + 16 * std::clamp((85 - bpm) / 30, 0.0, 1.0));
    const double b = ck.beat - (ck.lateNow() + lay) / bl;
    const long bar = long(std::floor(b / 4));
    if (!ck.valid || kBallad <= 0) {
      ballad_ = false;
      balladBeat_ = -1;
    } else {
      if (bar != balladBar_ || balladBeat_ < 0) {
        balladBar_ = bar;
        ballad_ = ck.jazz && std::lround(ck.beatsPerBar) == 4 && bpm < (ballad_ ? 90 : 85) && swirlFor_ > 4 * bl && !rhAway_ && !handKept && !ck.snareIn(4 * bar - 4, 4 * bar + 4.2);
      }
      if (handKept || rhAway_) ballad_ = false;
      if (ballad_ && !balladSaid_) { balladSaid_ = true; std::fprintf(stderr, "  (the brushes: a ballad's hands from %.1f s: the left sweeps, the right slaps 2 and 4%s)\n", ck.now, knob("PJ_SNARE_WHISPER", 1) > 0 ? " and whispers the triplets" : ""); }
      if (ballad_ && balladBeat_ >= 0 && b > balladBeat_ && b - balladBeat_ < 0.5) {
        const bool busy = ck.melodyNow() >= kRoom;
        double soft = busy ? std::pow(10.0, -4 * 0.8 / 20) : 1;
        for (const SongClock::TapCue& c : ck.tapCues)
          if (ck.beat >= c.b0 && ck.beat < c.b1 && c.kind != SongClock::kTapAnswer) soft = std::pow(10.0, -6 * 0.8 / 20);
        auto stroke = [&](double at, double level, bool flat) {  // (at: in the bar, beats; level: of a slap's loudness)
          at += 4.0 * bar;
          if (!(at > balladBeat_ && at <= b)) return;
          const double R0 = s.batter().radius();
          const double r = ((flat ? 0.34 : 0.45) + 0.04 * (ur() - 0.5)) * R0, th = -0.6 + 0.15 * (ur() - 0.5);
          rh.jump(r * std::cos(th), r * std::sin(th), 1.2);
          const double v = ownSpeed(kVel + 5 * (ur() - 0.5), dyn_) * slapGain() * soft * fastPow(level, 0.8);  // (1.25 dB of sound a dB of speed)
          if (flat) hit(rh, v, 0.5e-3, 1.5e-3, 0.03);
          else hit(rh, v, 2.5e-3, 0.7e-3, 0.02);
          rhT_ = -1;
          slapT_ = 0.15;
        };
        Rng br((uint64_t(0xba11ad) << 32) | uint32_t(bar));  // (the bar's own draw)
        const bool cue = bar % 8 == 7 && br.unit() < 0.5;
        stroke(1, 1, true);
        stroke(3, 1.06, true);
        if (!busy && soft == 1) {
          stroke(1.667, kGhost, false);
          stroke(3.667, cue ? 0.6 : kGhost, cue);
        }
      }
      balladBeat_ = b;
    }
    balladIn_ += ((ballad_ ? 1.0 : 0.0) - balladIn_) * std::min(1.0, dt / (2 * bl));
  }
  // A swirl going on and on: after eight bars of it, its phrases (four bars) now and then
  // lighter (about one in three, to 55 .. 70 %), easing there over a beat; and when no strokes
  // come, a slap of the right hand into the round now and then, on two or four (fewer in the
  // lighter phrases). Seeded by the phrase and the beat: the same song, the same shaping.
  {
    static const double kArc = knob("PJ_SNARE_ARC", 1), kSlaps = knob("PJ_SNARE_SLAPS", 1);
    const SongClock& ck = SongClock::get();
    swirlFor_ += dt;
    const double beatNow = ck.valid ? ck.beat : swirlFor_ / std::max(pulse_, 0.2);
    const double barLen = 4 * (ck.valid ? ck.beatLen : std::max(pulse_, 0.2));
    if (kArc > 0 && swirlFor_ > 8 * barLen) {
      const long phrase = ck.valid ? long(beatNow / 16) : long(swirlFor_ / 8);
      if (phrase != arcPhrase_) {
        arcPhrase_ = phrase;
        Rng hr((uint64_t(0xa7c) << 32) | uint32_t(phrase));  // (the phrase's own draws: the same phrase, the same arc)
        const double u = hr.unit(), w = hr.unit();
        arcTo_ = u < 0.35 && !ballad_ ? 1 - kArc * (0.3 + 0.15 * w) : 1;
      }
    } else {
      arcTo_ = 1;
    }
    arc_ += (arcTo_ - arc_) * std::min(1.0, dt / (barLen / 4));
    const long beatI = long(std::floor(beatNow));
    if (beatI != lastBeat_) {
      lastBeat_ = beatI;
      const int bar = ck.valid ? std::max(1, int(std::lround(ck.beatsPerBar))) : 4;
      const int inBar = int(((beatI % bar) + bar) % bar);
      const bool slapBeat = bar == 3 ? inBar == 1 : (bar == 2 || bar == 4) && inBar % 2 == 1;  // (a waltz's on 2; other bars: none)
      Rng hr((uint64_t(0x51a) << 32) | uint32_t(beatI));  // (the beat's own draw)
      const double u = hr.unit();
      if (kSlaps > 0 && swirlFor_ > 8 * barLen && slapBeat && !time && !handKept && !tapHand_ && !ballad_ && !rhAway_ && rhT_ < 0 &&
          sinceTap_ > 2 * barLen / 4 && u < kSlaps * 0.22 * arc_ && (ck.melody.empty() || ck.melodyNow() < kRoom)) {
        const double R0 = s.batter().radius();
        const double r = (0.3 + 0.15 * ur()) * R0, th = -0.6 + 0.3 * (ur() - 0.5);
        rh.jump(r * std::cos(th), r * std::sin(th), 1.2);
        hit(rh, ownSpeed(80 + int(20 * ur()), dyn_) * slapGain(), 0.5e-3, 3e-3, 0.035);
        rhT_ = -1;
        slapT_ = 0.15;
      }
    }
  }
  // The swirl with two hands (the author, 2026-11-28: "swoosh could be 'two handed' most of the time with the other
  // brush tapping the membrane tsuuuuuuuuuu-tsut-tsut-uuuuuuu-tsu-tsutsu"). When no strokes come from the file, the
  // left hand goes round and the right, off its own circle, taps a light figure on the head: three phrases of
  // two bars in four (PJ_SNARE_TAPS, 0.75), from the swirl's second bar on; in the others both hands go round as
  // before. The figures, in the bar's beats, the off-beats swung: on 2 and 4; "2 and", "4 and" with them; 2, 4
  // "and"; and 2 "and", 4 with the two quick ones after it (not in a fast tempo). The first of a group a little
  // harder, each tap a little elsewhere on the head, towards its edge: a bright "tsut", not a slap.
  {
    static const double kTaps = knob("PJ_SNARE_TAPS", 0.75), kTapVel = knob("PJ_SNARE_TAP_VEL", 72);  // (the taps' velocity on the file's scale: a group's first; the others 12 under)
    const SongClock& ck = SongClock::get();
    const double bl = ck.valid ? ck.beatLen : std::max(pulse_, 0.2);
    const double beatNow = ck.valid ? ck.beat - ck.lateNow() / std::max(bl, 0.1) : swirlFor_ / bl;  // (the band's beat)
    // (the bar: two of three beats, or of four, also for a bar of two; none in other bars. Until 2026-12-20 four beats
    // whatever the bar: a waltz's taps went across its bar lines)
    const int bpb = ck.valid ? int(std::lround(ck.beatsPerBar)) : 4, barN = bpb == 3 ? 3 : 4;
    const bool free = kTaps > 0 && (bpb == 2 || bpb == 3 || bpb == 4) && !time && !handKept && !ballad_ && !rhAway_ && rhT_ < 0 && swirlFor_ > 4 * bl && sinceTap_ > 2 * bl;
    const long phrase = long(std::floor(beatNow / (2 * barN)));
    if (phrase != tapPhrase_) {
      tapPhrase_ = phrase;
      tapRng_.reseed(streamSeed(Stream::kSnareTaps, voice_, uint32_t(phrase) & 0xffff));
      const double u = 0.5 + 0.5 * tapRng_.uniform(), w = 0.5 + 0.5 * tapRng_.uniform();
      tapFig_ = u >= kTaps ? -1 : bl < 0.3 ? int(w * 2) * 2 : int(w * 4);  // (fast: the plain figures, 0 and 2)
    }
    static const double kFig[4][5] = {{1, 3, -1, -1, -1}, {1, 1.667, 3, 3.667, -1}, {1, 3, 3.667, -1, -1}, {1, 1.667, 3, 3.333, 3.667}};
    // (a waltz's: on 2 and 3; the swung "and" of 2 and 3; on 2 alone; on 2 and the "and" of 3)
    static const double kFig3[4][5] = {{1, 2, -1, -1, -1}, {1.667, 2, -1, -1, -1}, {1, -1, -1, -1, -1}, {1, 2.667, -1, -1, -1}};
    const auto& kFigs = barN == 3 ? kFig3 : kFig;
    // The hand listens (the author, 2026-11-28: the taps "could thin out under a singer or a bass solo and answer
    // the soloist's phrase ends"; the file player's reading of the song, SongClock::tapCues). Under a singer: the
    // plain 2 and 4 only, 6 softer. In a bass solo: the same, 8 softer, in half of the phrases. After a
    // phrase end: the figure left, and an answer in the gap on the swung grid from its first beat or off-beat:
    // two taps, three where there is room, the first 5 harder; in the phrases without a figure too.
    int mode = -1;
    double a0 = 0, a1 = 0;
    if (ck.valid) {
      const std::vector<SongClock::TapCue>& cues = ck.tapCues;
      if (beatNow < tapBeat_ || tapCue_ > cues.size()) tapCue_ = 0;  // (the song begun anew)
      while (tapCue_ < cues.size() && cues[tapCue_].b1 <= beatNow) ++tapCue_;
      if (tapCue_ < cues.size() && cues[tapCue_].b0 <= beatNow) { mode = cues[tapCue_].kind; a0 = cues[tapCue_].b0; a1 = cues[tapCue_].b1; }
    }
    int fig = tapFig_, soft = 0;
    // (the melody has the room: no taps)
    if (fig >= 0 && ck.melodyNow() >= kRoom) fig = -1;
    if (mode == SongClock::kTapThin && fig >= 0) fig = 0, soft = std::max(soft, 6);
    if (mode == SongClock::kTapHush && fig >= 0) fig = phrase & 1 ? -1 : 0, soft = 8;
    const bool answer = mode == SongClock::kTapAnswer && kTaps > 0;
    auto tap = [&](int vel) {
      const double R0 = s.batter().radius();
      const double r = (0.45 + 0.07 * tapRng_.uniform()) * R0, th = -0.6 + 0.15 * tapRng_.uniform();
      rh.jump(r * std::cos(th), r * std::sin(th), 1.2);
      hit(rh, ownSpeed(std::max(4, vel + int(4 * tapRng_.uniform())), dyn_) * arc_, (3.0 + 0.8 * tapRng_.uniform()) * 1e-3, 0.7e-3, 0.03);
      rhT_ = -1;
      slapT_ = 0.1;
    };
    tapHand_ = ballad_ || (free && (answer || fig >= 0));
    if (tapHand_ && !ballad_ && tapBeat_ >= 0 && beatNow > tapBeat_ && beatNow - tapBeat_ < 1) {
      if (answer) {
        // (the grid: every beat and its swung off-beat; the answer from the first of them in the gap)
        const double g = std::floor(a0);
        const double first = a0 <= g ? g : a0 <= g + 0.667 ? g + 0.667 : g + 1;
        const bool on = first - std::floor(first) < 0.1;
        // (in a fast tempo no quick pair: the tap and the one a beat after it)
        const double at[3] = {first, first + (bl < 0.3 ? 1 : on ? 0.667 : 0.333), first + (bl < 0.3 ? 2 : 1)};
        const int n = at[2] <= a1 - 0.2 ? 3 : at[1] <= a1 - 0.2 ? 2 : at[0] <= a1 - 0.2 ? 1 : 0;
        for (int k = 0; k < n; ++k)
          if (at[k] > tapBeat_ && at[k] <= beatNow) tap(int(kTapVel) + (k == 0 ? 8 : -5));
      } else {
        const double bar0 = barN * std::floor(tapBeat_ / barN);
        for (int rep = 0; rep < 2; ++rep)
          for (int k = 0; k < 5 && kFigs[fig][k] >= 0; ++k) {
            const double at = bar0 + barN * rep + kFigs[fig][k];
            if (!(at > tapBeat_ && at <= beatNow)) continue;
            const bool lead = k == 0 || kFigs[fig][k] - kFigs[fig][k - 1] > 1;
            tap(int(kTapVel) - (lead ? 0 : 12) - 2 * soft);
          }
      }
    }
    tapBeat_ = beatNow;
  }
  // One whoosh that never stops: the left hand goes round in smooth circles.
  //   - Its tempo is the song's beat (a MIDI file's own; alone: the pulse
  //     heard in the strokes), a turn by the song's plan (swirlTurn), alone
  //     the same without the texture: 0.3 to 0.8 s a turn whatever the tempo.
  //   - Each turn has its pull: through one part of the circle (drawn
  //     towards the drummer) the hand speeds up and bears down, and eases
  //     round the rest. The pull falls on the beat: the second and the
  //     fourth when a turn takes two.
  const SongClock& clock = SongClock::get();
  const double B = clock.valid ? clock.beatLen : pulse_;
  // (PJ_SNARE_TURN: the beats a turn takes, whatever the tempo; 0: as above. A turn a beat or less: the pulls on 2 and 4 the
  // stronger, PJ_SNARE_TURN24.)
  static const double kTurn = knob("PJ_SNARE_TURN", 0), k24 = knob("PJ_SNARE_TURN24", 0.35);
  if (kTurn > 0) turnBeats_ = kTurn;
  else if (clock.valid && !clock.swirlTurns.empty()) {
    double want = clock.swirlTurns.front().second;
    for (const auto& [from, turn] : clock.swirlTurns)
      if (clock.beat >= from - 0.01) want = turn;
    // (the tempo moving within the phrase: never over a second (a ballad's slow turn, 2 beats under ~85 a minute: 3 s),
    // nor under a quarter of one; back only well inside)
    // (the circles: a ballad's bar up to 5 s, a bar at 48 a minute; a circle in two beats up to 1.5 s, two beats at 80)
    const double most = want >= 4 && B > 0.6 && snareCircles() ? 5.0 : want >= 2 && B > 0.6 ? 3.0 : want >= 2 && snareCircles() ? 1.5 : 1.0;
    if (want * B * turnCut_ > most) turnCut_ *= want == 3 ? 1 / 3.0 : 0.5;
    else if (want * B * turnCut_ < 0.25) turnCut_ *= 2;
    else if (turnCut_ != 1 && want * B < 0.85 * most && want * B > 0.3) turnCut_ = 1;
    turnBeats_ = std::clamp(want * turnCut_, 0.5, 4.0);
  } else {
    turnBeats_ = swirlTurn({60 / std::max(B, 0.1), 2.2, false, clock.valid ? clock.beatsPerBar : 4.0}, turnBeats_);
  }
  // With the ride's figure r---r-r- (the owner, 2026-11-30: "two ding, ding-a's match a swoosh", and notes by tempo), by the figure's quarter note:
  //   0  under 85 a minute: a wide circle a figure, quickest on its second stroke (2 and 4): one sweep over two would stall;
  //   1  to 115: one lazy figure of eight over two figures (a bar), turning on their first strokes (1 and 3), quickest on 2 and 4;
  //   2  to 150: one oval over two figures, turning on 2 and 4, gathering through the skip into 3 and 1;
  //   3  quicker: short lateral strokes, there and back a figure, turning on each of its strokes, a snap on 2 and 4.
  // (PJ_SNARE_FIGURE_WAY: one of them whatever the tempo. Kept until 4 % past a border.)
  static const int kWay = int(knob("PJ_SNARE_FIGURE_WAY", -1));
  // (The eight, swelling into 2 and 4 in the ride's gap, up to PJ_SNARE_FIGURE_OVAL a minute, the oval above it to 150: 150, none; 115, as at first. The owner,
  // 2026-12-01, of the oval at 130: "something is off", "the ride hides the swoosh": its swells, through the skip on to 1 and 3, lie where the ride is busiest.)
  static const double kOval = knob("PJ_SNARE_FIGURE_OVAL", 150);
  const SongClock::Figure* figure = nullptr;
  if (clock.valid && handKept && kTurn <= 0)
    for (const SongClock::Figure& f : clock.figures)
      if (clock.beat >= f.b0 - 0.5 && clock.beat < f.b1) figure = &f;
  if (figure) {
    const double bpm = 120 / (figure->len * std::max(B, 0.05)), at[3] = {85, kOval, 150};
    int way = 0;
    for (int i = 0; i < 3; ++i)
      if (bpm >= at[i] * (figureIn_ < 0.01 ? 1 : figureWay_ > i ? 0.96 : 1.04)) way = i + 1;
    figureWay_ = kWay >= 0 ? std::min(kWay, 3) : way;
    turnBeats_ = (figureWay_ == 1 || figureWay_ == 2 ? 2 : 1) * figure->len;
    // Way 1 has two motions, both kept (the owner, 2026-12-01: "I don't know which is better -- I need more time and experience, can we keep both in a
    // meaningful way"): under a busy melody an even round oval, plain, its lulls alike; where the melody leaves room the eight, with the deeper lulls.
    // Eight bars at a time, by the melody of those bars; the hand goes over between them, over two beats. (PJ_SNARE_FIGURE_ROUND: -1 so; 0 always the
    // eight; 1 always the round. _ROUND_AT: how busy.)
    static const int kRound = int(knob("PJ_SNARE_FIGURE_ROUND", -1));
    static const double kRoundAt = knob("PJ_SNARE_FIGURE_ROUND_AT", 0);
    double to = kRound;
    if (kRound < 0) {
      const double len = 8 * std::max(1.0, clock.beatsPerBar);
      const long ph = long(std::floor((clock.beat + 0.5) / len));
      if (ph != roundPhrase_) {
        roundPhrase_ = ph;
        std::vector<double> by;  // (each phrase's melody; the piece's middle one between busy and not, within 0.45 and 0.85: _ROUND_AT 0)
        double here = 0;
        for (long p = 0; double(p) * len < double(clock.melody.size()); ++p) {
          double sum = 0, n = 0;
          for (long b = long(p * len), e = long((p + 1) * len); b < e && b < long(clock.melody.size()); ++b) { sum += clock.melody[b]; ++n; }
          if (n > 0) by.push_back(sum / n);
          if (p == ph && n > 0) here = sum / n;
        }
        double at = kRoundAt;
        if (at <= 0 && !by.empty()) {
          std::nth_element(by.begin(), by.begin() + by.size() / 2, by.end());
          at = std::clamp(by[by.size() / 2], 0.45, 0.85);
        }
        roundTo_ = here >= at ? 1 : 0;
      }
      to = roundTo_;
    }
    roundIn_ += (to - roundIn_) * (figureIn_ < 0.01 ? 1.0 : std::min(1.0, dt / (2 * std::max(B, 0.1))));
  }
  // (the ballad's sweep: a bar, two pulls on 2 and 4, the circles; two beats before, or where a bar would take over 5 s)
  if (ballad_ && !figure && kTurn <= 0) turnBeats_ = snareCircles() && 4 * B <= 5 ? 4 : 2;
  static const bool kStraight = knob("PJ_SNARE_STRAIGHT", 1) > 0;
  const bool straightNow = kStraight && clock.valid && clock.straight && !figure && kTurn <= 0;
  if (straightNow) turnBeats_ = 2;  // (there and back: a pull a quarter note, a push the next)
  figureIn_ += ((figure ? 1.0 : 0.0) - figureIn_) * std::min(1.0, dt / std::max(B, 0.1));
  if (figure) figure_ = *figure;
  const double P = turnBeats_ * B;
  const int ti = std::min(int(phase_ / (2 * kPi) * kWarp), kWarp - 1);
  static const double kLag = knob("PJ_SNARE_LAG", 1);
  double swungPace = 1, late = 0.0084, deep = 0.42;
  if (clock.valid && !clock.swirlLate.empty()) {
    const double q = std::clamp(clock.beat, 0.0, double(clock.swirlLate.size()) - 1.001);
    const size_t k = std::min(clock.swirlLate.size() - 1, size_t(q)), k1 = std::min(k + 1, clock.swirlLate.size() - 1);
    late = clock.swirlLate[k] + (q - k) * (clock.swirlLate[k1] - clock.swirlLate[k]);
    deep = clock.swirlDeep[k];
  }
  // The wheel (the owner, 2026-11-30: "an independent wheel (rotator with real and cosine part) and the rhythm of the piece
  // would give it speed, it would also try to maintain its own speed or prepare for a new speed"): z' = i w z, |z| held at 1.
  //     w' = (W - w) / inertia:  its own speed kept, drawn over `inertia` (PJ_SNARE_INERTIA, 2 beats) to the speed W the piece
  // asks for, W already on its way to the next one two beats before a change. Each stroke of those who keep the time (the ride, the foot, the
  // bass) tells the wheel where that beat is: it is pushed, in its place by PJ_SNARE_PUSH (0.22 of what it is off) and in its speed, and flies
  // on by itself between them, and where nobody plays.
  {
    static const double kInertia = knob("PJ_SNARE_INERTIA", 2), kPush = knob("PJ_SNARE_PUSH", 0.22);
    // (PJ_SNARE_CREST: the hand this share of a turn early; the swirl is loudest, by the place on the head, 0.16 of a turn after its pull)
    static const double kCrest = knob("PJ_SNARE_CREST", 0);
    static const double kFigureCrest = knob("PJ_SNARE_FIGURE_CREST", 0.0);  // (with the ride's figure: the hand this share of a turn early)
    // Where in its turn the wheel should be at this beat: (the pull's middle half a turn's time after the turn's first beat; of a turn a beat
    // or less, on it; the eighths swung 3 : 2; the hand behind it by SongClock::swirlLate, PJ_SNARE_LAG scaling it).
    const double pullT = warpT_[int(pullAt_ * kWarp)];
    auto wantAt = [&](double beat) {
      double b = beat - kLag * late / std::max(B, 0.1) + (figure ? kFigureCrest : kCrest) * turnBeats_;
      if (turnBeats_ < 1) {
        const double f = b - std::floor(b);
        b = std::floor(b) + (f < 0.6 ? f / 1.2 : 0.5 + (f - 0.6) / 0.8);
      }
      if (figure) {  // (0: a turnaround)
        const double w = (b - figure->phase - (figureWay_ == 2 ? 0.5 * figure->len : 0.0)) / turnBeats_;
        return w - std::floor(w);
      }
      // (a turn of two beats or more: its pull on the second beat of it, 2 (and 4); a beat or less, on it)
      const double w = turnBeats_ <= 1 ? b / turnBeats_ + pullT : (b - 1) / turnBeats_ + pullT;
      return w - std::floor(w);
    };
    if (turnBeats_ < 1 && clock.valid) {
      const double b = clock.beat - kLag * late / std::max(B, 0.1), f = b - std::floor(b);
      swungPace = f < 0.6 ? 1 / 1.2 : 1 / 0.8;
    }
    double W = 1 / P;
    if (clock.valid && kTurn <= 0)  // (the next speed, prepared: over the two beats before it)
      for (const auto& [from, turn] : clock.swirlTurns)
        if (const double to = from - clock.beat; to > 0.01 && to < 2 && turnCut_ == 1) W *= fastPow(turnBeats_ / turn, 1 - to / 2);
    const bool fresh = wSpeed_ <= 0 || (clock.valid && (clock.now < wNow_ - 0.001 || clock.now > wNow_ + 0.5));
    if (fresh) {  // (begun, or begun elsewhere in the song: as if it had been turning)
      useWarp(warpFor(turnBeats_));
      wSpeed_ = W;
      const double ph = clock.valid ? 2 * kPi * wantAt(clock.beat) : phase_;
      wRe_ = std::cos(ph);
      wIm_ = std::sin(ph);
      wShove_ = 0;
      wPulse_ = 0;
      while (wPulse_ < clock.pulses.size() && clock.pulses[wPulse_].t < clock.now) ++wPulse_;
    }
    wNow_ = clock.valid ? clock.now : -1;
    wSpeed_ += (W - wSpeed_) * std::min(1.0, dt / (std::max(0.05, kInertia) * B));
    auto push = [&](double beat, double w) {  // (a beat heard now)
      const double is = std::atan2(wIm_, wRe_) / (2 * kPi) + wShove_;
      double err = wantAt(beat) - is;
      err -= std::floor(err + 0.5);
      const bool far = std::fabs(wSpeed_ * P - 1) > 0.15;  // (on its way to another speed: its place comes after)
      const double by = kPush * w * (far ? 0.2 : 1.0) * std::clamp(err, -0.25, 0.25);
      wShove_ += by;
      wSpeed_ = std::clamp(wSpeed_ * (1 + 0.12 * by * turnBeats_), 0.5 * W, 2 * W);
    };
    if (clock.valid && !clock.pulses.empty()) {
      for (; wPulse_ < clock.pulses.size() && clock.pulses[wPulse_].t <= clock.now; ++wPulse_) push(clock.pulses[wPulse_].beat, clock.pulses[wPulse_].w);
    } else if (clock.valid) {
      const double b0 = clock.beat - dt / std::max(B, 0.1);  // (no one to hear: the song's own beat)
      if (std::floor(b0) != std::floor(clock.beat)) push(std::floor(clock.beat), 1);
    }
    const double give = wShove_ * std::min(1.0, dt / 0.04);  // (a shove, over 40 ms)
    wShove_ -= give;
    const double da = 2 * kPi * (wSpeed_ * swungPace * dt + give), c = std::cos(da), sn = std::sin(da), re = wRe_;
    wRe_ = re * c - wIm_ * sn;
    wIm_ = re * sn + wIm_ * c;
    const double g = 0.5 * (3 - (wRe_ * wRe_ + wIm_ * wIm_));
    wRe_ *= g;
    wIm_ *= g;
  }
  // No two rounds alike. At the top of each turn the hand takes new aims for
  // the next one and eases into them over the turn:
  //   - where on the head: for a few turns it works nearer the rim (a
  //     brighter hiss), then nearer the middle (warmer), then back (the
  //     drummer leaning: it holds two to four turns, then more often than
  //     not goes over to the other side);
  //   - how wide and how round the circle is, a little;
  //   - how the brush is held: its slant (the fan's angle) and its weight;
  //   - how strong that turn's pull is;
  //   - and now and then, at the end of a phrase (every eighth turn, most
  //     times), one turn is not a circle but a sweep across and back, flat.
  static const double kSteady = knob("PJ_SNARE_STEADY", 0.8), kBear = knob("PJ_SNARE_BEAR", 1.6), kAlone = knob("PJ_SNARE_ALONE", 2.2), kFigureLoad = knob("PJ_SNARE_FIGURE_LOAD", 1);
  // (As loud as without the figure. The circle's, under 85, PJ_SNARE_FIGURE_SLOW: heavier, the owner, 2026-12-01: "could be a bit louder, it doesn't
  // seem to do its work"; and the more the slower, the brush moving slower: below.)
  static const double kWayLoad[4] = {knob("PJ_SNARE_FIGURE_SLOW", 4.0), 2.4, 2.6, 2.2};
  // (The left hand alone under the ride: over a bar into it and out of it.)
  alone_ += ((handKept && turnBeats_ <= (snareCircles() ? 2.01 : 1.0) ? 1.0 : 0.0) - alone_) * std::min(1.0, dt / (2 * std::max(B, 0.1)));
  if (phase_ < lastPhase_ - kPi) {  // (round)
    ++turn_;
    useWarp(warpFor(turnBeats_));
    // (Under the ride its quick turns, of a beat or less, are alike: what is heard through the cymbal is then the turn itself, not the difference
    // from one turn to the next, which comes over two and four beats: a slower, confused swirl. PJ_SNARE_STEADY, how much.)
    const double v = vary_ * (1 - kSteady * std::max({alone_, figureIn_, balladIn_})), k24now = k24 * (1 - 0.7 * alone_);
    if (--zoneHold_ <= 0) {
      if (ur() < 0.65) zone_ = -zone_;
      zoneHold_ = 2 + int(3 * ur());
    }
    for (int h = 0; h < 2; ++h) {
      Round& r = aim_[h];
      const double z = zone_ * (h ? -1 : 1);  // (as one hand goes out the other comes in)
      r.cx = v * (0.11 * z + 0.06 * (ur() - 0.5));
      r.cy = v * 0.08 * (ur() - 0.5);
      r.rx = 1 + v * (0.16 * z + 0.26 * (ur() - 0.5));
      r.ry = 1 + v * (0.16 * z + 0.26 * (ur() - 0.5));
      r.ang = v * 0.5 * (ur() - 0.5);
      r.load = 1 + v * (0.2 * z + 0.5 * (ur() - 0.5));
      r.pull = (1 + v * 1.0 * (ur() - 0.5)) * (1 + 0.7 * kLag * (deep - 0.42));  // (deep: it trails more, and catches up more)
      if (turnBeats_ <= 1 && clock.valid) {  // (the beat this turn's pull falls on)
        const double on = clock.beat + turnBeats_ * warpT_[int(pullAt_ * kWarp)];
        const bool off = turnBeats_ < 1 && std::fabs(on - std::round(on)) > 0.25;
        const long in = std::lround(on) % std::max(1L, std::lround(clock.beatsPerBar));  // (a waltz's: on 2)
        r.pull *= off ? 1 - 1.5 * k24now : (in & 1) ? 1 + k24now : 1 - k24now;
      }
      // (straight eighths, a bossa: the owner's pasted guide 2026-12-12, "circular sweeps often sound mushy. Switch to linear,
      // rhythmic strokes -- pulling straight back toward your body and pushing straight forward", built on the owner's ask: every
      // turn the line there and back, a stroke a quarter note, PJ_SNARE_STRAIGHT 1)
      if (straightNow) r.wipe = h == 0 ? 1 : 0;
      else r.wipe = v > 0 && turn_ % 8 == 7 && ur() < 0.7 * v && h == 0 && !figure && !ballad_ && clock.melodyNow() < kRoom ? 1 : 0;
    }
  }
  lastPhase_ = phase_;
  const double ease = std::min(1.0, dt * 4 / P);  // (a quarter of a turn to get there)
  for (int h = 0; h < 2; ++h) {
    Round &r = now_[h], &a = aim_[h];
    r.cx += (a.cx - r.cx) * ease; r.cy += (a.cy - r.cy) * ease;
    r.rx += (a.rx - r.rx) * ease; r.ry += (a.ry - r.ry) * ease;
    r.ang += (a.ang - r.ang) * ease; r.load += (a.load - r.load) * ease;
    r.pull += (a.pull - r.pull) * ease; r.wipe += (a.wipe - r.wipe) * ease;
  }
  const Round& rl = now_[0];
  const double pull = 1 + rl.pull * (warpW_[ti] - 1);  // 1 at ease .. more at the pull's middle
  // (a quicker turn is lighter on the head, so that the swirl is as loud as with the turns its level was set by: two beats, one under 71 a minute,
  // four over 267; PJ_SNARE_TURNLOAD the exponent, 0: none)
  static const double kTurnLoad = knob("PJ_SNARE_TURNLOAD", 1);
  const double usual = 2 * B > 1.7 ? 1 : 2 * B < 0.45 ? 4 : 2;
  // (The weight: what is asked for, or the strokes' own, drawn over two beats, so that keys pressed and let go do not jolt the hand.)
  {
    const double to = asked ? held_ * load_ : ownLoad_;
    weight_ = weight_ <= 0 ? to : weight_ + (to - weight_) * std::min(1.0, dt / (2 * std::max(B, 0.1)));
  }
  const double load = weight_ * arc_ * fastPow(turnBeats_ / usual, kTurnLoad);
  // (The hand's angle: the wheel's, drawn on by the arm: quicker through the pull, easing round the rest, as much as this round's pull.)
  {
    double u = std::atan2(wIm_, wRe_) / (2 * kPi);
    u -= std::floor(u);
    int i = int(std::upper_bound(warpT_, warpT_ + kWarp, u) - warpT_) - 1;
    i = std::clamp(i, 0, kWarp - 1);
    const double t0 = warpT_[i], t1 = i + 1 < kWarp ? warpT_[i + 1] : 1.0;
    const double bent = (i + (u - t0) / std::max(1e-9, t1 - t0)) / kWarp;
    phase_ = 2 * kPi * (u + (1 - figureIn_) * (1 - balladIn_) * std::clamp(rl.pull, 0.0, 2.0) * (bent - u));  // (the sweep: no pull, its two halves alike)
    phase_ -= 2 * kPi * std::floor(phase_ / (2 * kPi));
  }
  // (The sweep across and back: the same turn, its far side folded flat.)
  const double sy = (1 - rl.wipe) * std::sin(phase_) + rl.wipe * (straightNow ? 0.08 : 0.3) * std::sin(2 * phase_);
  // (With the ride's figure: the motion by its way: wide and round; wide and a figure of eight; an oval of 4 to 5 inches' half; short and flat. Nearer the head's
  // middle, so that the two ends sound alike.)
  static const double kWide[4] = {1.1, 1.1, 0.95, 0.6}, kFlat[4] = {0, 0.7, 0.35, 0.8}, kEight[4] = {0, 0.35, 0, 0};
  const double ov = figureWay_ == 1 ? roundIn_ : 0.0, cen = figureIn_ * ov;  // (the round: an even oval about the head's middle, its ends on 1 and 3 alike)
  const double wide = 1 + figureIn_ * (kWide[figureWay_] - 0.05 * ov - 1), eight = figureIn_ * kEight[figureWay_] * (1 - ov), flat = kFlat[figureWay_] - 0.4 * ov;
  const double syf = (1 - eight) * (1 - figureIn_ * flat) * sy + eight * std::sin(2 * phase_);
  const double xl = (-0.26 + 0.12 * figureIn_ + 0.10 * cen + rl.cx + 0.36 * wide * rl.rx * std::cos(phase_)) * R, yl = (0.08 - 0.06 * cen + rl.cy + 0.33 * rl.ry * syf) * R;
  // Under the ride (PJ_SNARE_UNDER_RIDE: 1 the sweep goes on as ever; 0, after the owner's notes of 2026-12-01, "usually no": it trades places with it).
  // 0, the default ("lifts is better, but perhaps the remaining brushes should be more rhythmic, simple, repetitive and less loud"): the sweep only in a slow piece (a ballad's, under 85
  // a minute, out again over 90) or over a brushed ride; else the left hand lifts after the ride's first beat. The file's own strokes are then short
  // and softer (PJ_SNARE_UNDER_DB). In the last bar before the ride the sweep grows (to 1.35), and it comes back over the ride's last bar.
  {
    static const double kUnder = knob("PJ_SNARE_UNDER_RIDE", 0);
    double to = 1;
    compT_ -= dt;
    if (kUnder <= 0 && clock.valid) {
      const double bt = clock.beat, bpm = 60 / std::max(B, 0.05);
      underSlow_ = bpm < (underSlow_ ? 90 : 85);
      const bool ok = underSlow_ || clock.brushedAt(bt) || (figure && figureWay_ == 3);  // (over 150 the short strokes with the ride's figure: "sounds right")
      if (clock.rideAt(bt)) {
        if (!ok && clock.rideAt(bt - 1)) {
          double left = 4;
          for (int i = 1; i <= 4; ++i)
            if (!clock.rideAt(bt + i)) { left = i - (bt - std::floor(bt)); break; }
          to = left < 4 ? std::clamp(1 - left / 4, 0.0, 1.0) : 0;
        }
      } else if (!ok) {
        for (int i = 1; i <= 4; ++i)
          if (clock.rideAt(bt + i)) { to = 1 + 0.35 * std::clamp(1 - (i - (bt - std::floor(bt))) / 4, 0.0, 1.0); break; }
      }
      under_ += (to - under_) * std::min(1.0, dt / (0.5 * std::max(B, 0.1)));
      const double b = bt - clock.lateNow() / std::max(B, 0.1);
      lifted_ = !ok && clock.rideAt(bt);
      // (The left hand then: one plain pattern that does not change, a soft dry tap on 2 and 4, PJ_SNARE_UNDER_VEL on the file's scale (0: none), where the
      // file has no stroke near it.)
      static const double kVel = knob("PJ_SNARE_UNDER_VEL", 40);
      if (lifted_ && kVel > 0 && under_ < 0.05 && !rhBusy && compBeat_ >= 0 && b > compBeat_ && b - compBeat_ < 1) {
        const long n = std::max(1L, std::lround(clock.beatsPerBar));
        const long at = long(std::floor(b));
        if (double(at) > compBeat_ && (at % n) % 2 == 1 && !(n == 3 && at % n != 1) && !clock.snareIn(at - 0.15, at + 0.15)) {
          lh.jump(-0.42 * R, 0.1 * R, 2.2);
          hit(lh, ownSpeed(kVel, dyn_), 3.0e-3, 0.7e-3, 0.03);
          compT_ = 0.15;
        }
      }
      compBeat_ = b;
    } else {
      under_ = 1;
      lifted_ = false;
    }
  }
  if (compT_ > 0) { s.wake(); return; }
  if (lh.up()) lh.jump(xl, yl, 2.2 + rl.ang);
  lh.place(xl, yl, 2.2 + rl.ang);
  // (Alone it bears down more through the pull and lets go more behind it, PJ_SNARE_BEAR, the turn's mean as it was, and carries the missing
  // hand's weight, PJ_SNARE_ALONE.)
  // (With the ride's figure it bears down in the swells and lets go into the turnarounds, PJ_SNARE_FIGURE_DEPTH; its mean 1.)
  double swell = 1;
  if (figureIn_ > 0.01) {
    static const double kDepth = knob("PJ_SNARE_FIGURE_DEPTH", 0.6);
    const double h = phase_ / (2 * kPi);
    if (figureWay_ == 0) {
      swell = 1 - kDepth * std::cos(phase_);  // (most on the second stroke, half a circle on)
    } else if (figureWay_ == 1) {
      swell = 1 - 0.5 * kDepth * std::cos(2 * phase_);
    } else {
      // Way 2: each half of the oval, from the second stroke to the next: gathering through the skip into the first, half way. Way 3: out, even; back,
      // gathering through the skip; the turn on the second a snap.
      const double u = figureWay_ == 2 ? 2 * h - std::floor(2 * h) : h, sk = std::clamp(figure_.skip, 0.7, 0.92);
      if (figureWay_ == 2) {
        const double x = u - 0.45, w = x < 0 ? 0.2 : 0.16;
        swell = 1 - 0.4 * kDepth + kDepth * 0.9 * std::exp(-0.5 * x * x / (w * w));
      } else {
        const double x = u - sk, w = x < 0 ? 0.14 : 0.08, y = u - 0.5, z = u - 0.25;
        swell = 1 - 0.5 * kDepth + kDepth * (0.6 * std::exp(-0.5 * z * z / 0.01) + 0.9 * std::exp(-0.5 * x * x / (w * w)) + 1.0 * std::exp(-0.5 * y * y / 0.0025));
      }
    }
  }
  // (A slow sweep's grip on the coating, PJ_SNARE_SLOW_GRIP, that of a round of 1.46 s, and _EXP its growth with the round's seconds: the owner, 2026-12-01: "the
  // slower woosh needs to be respectively louder, perhaps there is less friction or energy loss with the membrane". The circle under the ride and
  // the ballad's sweep. Heard: "all good, perhaps the slow grip can be 0.5 db less loud": 1.5 to 1.39, the ballad's x 0.93.)
  {
    static const double kGrip = knob("PJ_SNARE_SLOW_GRIP", 1.39), kExp = knob("PJ_SNARE_SLOW_GRIP_EXP", 1.0);
    const double by = fastPow(std::max(P, 0.05) / 1.46, kExp), circle = figureWay_ == 0 ? figureIn_ : 0.0;
    lh.setGrip(1 + circle * (std::clamp(kGrip * by, 1.0, 4.0) - 1) + (1 - circle) * balladIn_ * (std::clamp(0.93 * by, 1.0, 4.0) - 1));  // (the ballad's, by its seconds alone)
  }
  static const double kRoundLoad = knob("PJ_SNARE_FIGURE_ROUND_LOAD", 2.6);
  double wayLoad = kFigureLoad * (figureWay_ == 1 ? kWayLoad[1] + (kRoundLoad - kWayLoad[1]) * roundIn_ : kWayLoad[figureWay_]);
  if (figureWay_ == 0 && figureIn_ > 0.01)  // (its weight by the round's own seconds, 1.46 s at 82, not by the steps of `usual`)
    wayLoad *= std::clamp(P / 1.46, 0.9, 1.5) / fastPow(turnBeats_ / usual, kTurnLoad);
  const double bear = 0.5 + (kBear - 0.5) * alone_ * (1 - figureIn_), ease0 = std::max(0.3, 0.8 - 0.3 * (bear - 0.5));
  // The lying brush on its own weight. The owner 2026-12-12: "swooshing brush is not pushed towards the membrane but is there
  // more or less on its own weight, perhaps a bit of the weight of the hand, but no 'force' from the hand". PJ_SNARE_LIE 1: the
  // circling hands lie on the head with PJ_SNARE_LIE_N (0.25 N: the wires' share of a 50 g brush and a little of the hand),
  // a little more of the hand in loud playing and in some turns than others, never pressed into the pull: the beat in the circle
  // is the hand's speed alone. What the hand's press did for the loudness (the ballad's, the left hand alone under the ride,
  // the figure's, slow turns heavier, a louder band) is the sound's gain instead, as the press was heard: the swirl's level as
  // its load^0.84 (PJ_SNARE_LIE_EXP: the swirl alone at 80, 120 and 170 a minute within 0.4 dB of the pressed one; the whole
  // weight scaled x0.5 / x2 is -4.1 / +4.2 dB, 0.69, but a light hand's few wire ends sound more than that). 0: pressed, as before.
  static const bool kLie = knob("PJ_SNARE_LIE", 1) > 0;
  static const double kLieN = knob("PJ_SNARE_LIE_N", 0.25), kLieExp = knob("PJ_SNARE_LIE_EXP", 0.84);
  const double dynU = std::clamp(dyn_, 0.0, 1.0), lieW = kLieN * (0.85 + 0.3 * dynU) * std::sqrt(std::max(rl.load, 0.1));
  const double press = ease0 + bear * (1 - balladIn_) * (pull - 1) / std::max(pullNorm_, 1e-6) + 0.1 * balladIn_;
  const double pressHeld = ease0 + bear * (1 - balladIn_) * rl.pull * pullBump_ / std::max(pullNorm_, 1e-6) + 0.1 * balladIn_;
  const double under = under_ < 0.05 ? 0.0 : under_;
  const double handLoad = load * (1 + 0.35 * balladIn_) * (1 + (kAlone - 1) * alone_) * (1 + (wayLoad - 1) * figureIn_) * (1 + figureIn_ * (swell - 1)) * rl.load * dynK;
  const double lhLoad = under * (kLie ? lieW : handLoad * press);
  if (kLie) lh.setRestSound(swooshOut_ * fastPow(std::max(handLoad * pressHeld, 1e-4) / lieW, kLieExp));
  lh.rest(lhLoad);
  // The right hand, when it has no stroke to play: circling too, on its own
  // side and the other way round, half a turn behind (its pull falls where
  // the left hand eases). Between strokes that are coming it is in the air
  // (its stroke's own sweep done), on its way to the next.
  if ((rhAway_ || (handKept && slapT_ <= 0)) && !rhBusy && rhT_ < 0) rh.rest(0);  // (swirling on a cymbal: only the left hand circles here)
  slapT_ -= dt;
  if (tapHand_ && !rhBusy && slapT_ <= 0 && rh.load() > 0) rh.rest(0);  // (off its circle, to tap)
  // (a ballad's right hand between its slaps: the owner's pasted guide 2026-12-12, "use small, gentle inward sweeps or soft
  // double-time whispers underneath the melody so the band feels the slow triplet or eighth-note pulse", built on the owner's ask:
  // a short stroke inward from the right of the head on each triplet of the beat (each eighth in straight time), drawn over 0.7 of
  // it and lifted for the rest, on the brush's weight, PJ_SNARE_WHISPER_DB (-8) under the swirl's sound. PJ_SNARE_WHISPER 0: it
  // circles as the left hand does)
  static const bool kWhisper = knob("PJ_SNARE_WHISPER", 1) > 0;
  static const double kWhisperOut = std::pow(10.0, knob("PJ_SNARE_WHISPER_DB", -8) / 20);
  if (kWhisper && ballad_ && clock.valid && !time && !rhBusy && !rhAway_ && !handKept && slapT_ <= 0 && !tapHand_) {
    const double per = clock.straight ? 2 : 3, q = (clock.beat - clock.lateNow() / std::max(B, 0.1)) * per, f = q - std::floor(q);
    const long n = long(std::floor(q));
    if (f < 0.7) {
      const double go = f / 0.7, side = (n % 2 ? 1 : -1) * 0.05;  // (inward, each a little off the last)
      const double xr = (0.62 - 0.28 * go) * R, yr = (-0.10 + side + 0.04 * go) * R;
      if (rh.up()) rh.jump(xr, yr, kPi);
      rh.place(xr, yr, kPi);
      rh.setRestSound(swooshOut_ * kWhisperOut);
      rh.rest(kLieN * (0.6 + 0.3 * std::sin(kPi * go)) * (0.85 + 0.3 * dynU));
    } else if (rh.load() > 0) {
      rh.rest(0);
    }
    rhT_ = -1;
  } else if (!time && !rhBusy && !rhAway_ && !handKept && slapT_ <= 0 && !tapHand_) {
    const Round& rr = now_[1];
    double pr = phase_ + kPi;
    if (pr >= 2 * kPi) pr -= 2 * kPi;
    const double pullR = 1 + rr.pull * (warpW_[std::min(int(pr / (2 * kPi) * kWarp), kWarp - 1)] - 1);
    const double xr = (0.28 + rr.cx + 0.34 * rr.rx * std::cos(-pr)) * R, yr = (-0.06 + rr.cy + 0.32 * rr.ry * std::sin(-pr)) * R;
    if (rh.up()) rh.jump(xr, yr, 1.0 + rr.ang);
    rh.place(xr, yr, 1.0 + rr.ang);
    const double rhHand = 0.8 * load * rr.load * dynK, rhW = kLieN * (0.85 + 0.3 * dynU) * std::sqrt(std::max(rr.load, 0.1));
    if (kLie) {
      rh.setRestSound(swooshOut_ * fastPow(std::max(rhHand * (0.8 + 0.5 * rr.pull * pullBump_ / std::max(pullNorm_, 1e-6)), 1e-4) / rhW, kLieExp));
      rh.rest(rhW);
    } else {
      rh.rest(rhHand * (0.8 + 0.5 * (pullR - 1) / std::max(pullNorm_, 1e-6)));
    }
    rhT_ = -1;
  }
  s.wake();
}

void SnarePlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    control(m / fs_);
    m_.process(out + i, m);
  }
  blowing_ = !m_.snare().asleep();
}

}  // namespace pajupilli
