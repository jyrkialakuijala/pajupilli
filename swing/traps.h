// The drummer's traps: a dance drummer of the time had a table of things to play everyday sounds with. Each here is a small physical model:
//   struck   temple blocks (a clock's tick and tock), an engine's bell, a telephone's two gongs under its clapper, an alarm clock, a wheel over a rail
//            joint, a drop in a sink (a bubble whose pitch rises as it reaches the surface): some modes, each with its own decay, hit by a short soft push
//   blown    a locomotive's chime whistle and a kettle: jets on resonators, one a note, that start by themselves out of the steam's
//            noise (as the whistler's mouth, voices.h); the pitch comes up with the pressure
//   turned   a wheel with inertia whose teeth, pawls or pistons strike a body once each: a typewriter's carriage, a car's crank, a klaxon's diaphragm, an
//            engine through its exhaust, a washing machine's spin (its motor's slots, and once a turn the uneven load against the cabinet)
//   rushing  air or water let go: a backfire, wet washing thrown about, a hi-hat out of a car's window, thunder (many arrivals, the highs lost on the way)
//   rain     drops by chance (Poisson), few large and many small, each on its own spot of a tin roof; the harder it rains the more, over the far drops' hiss
//   stereo   a bass drum out of an overdriven amplifier, whose cone throws the car's loose boot lid against its lock at every swing; a washing machine's beep
//   birds    a syrinx: nearly a pure tone, whose pitch and strength the bird moves fast (cuckoo, great tit, blackbird, chaffinch, owl)
//   beasts   folds that puff and a throat with three resonances that move: a cow, a lamb, a pig (mostly breath), two wolves, a cock
//   fire     snaps by chance, each of which makes the next likelier for a moment, over the flames' low flutter; a match
//   church   three bells
//   water    a wave that rises, breaks and runs back; wind; a gull; a foghorn, blown as the whistles are
//   café     a cup on its saucer, two glasses, and talk: five people with folds and throats of their own, none of them understood
//   night    crickets (a comb of the wing drawn three times a chirp), a frog
//   record   a needle in a groove of 78 turns a minute: the same scratch at every turn, dust by chance, and hiss
//   station  a chime of two bars, and the announcer: a voice through a horn loudspeaker, whom nobody has ever understood
//   steps    a leather sole and a high heel on stone; many people, a dozen walkers each at a pace and in shoes of their own; a skate's stroke and its toe's pick
//   dance    claves, castanets, a cowbell, two congas, a guiro, maracas, a snare drum (longer than 0.15 s: a roll that grows)
//   steam    a cylinder's exhaust up the chimney, or let out beside the wheels: turbulence, brighter while its pressure is high
// A sound may be near (on the bandstand) or far: then the air has taken its highs, it is soft, and it comes by many ways, over a valley and back from
// the houses (four allpass filters, one after another, of 23 to 79 ms: no colour of their own, only time).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../src/rng.h"

namespace swing {

enum Trap { kTick, kTock, kEngineBell, kPhoneRing, kAlarmRing, kRailJoint, kDrop, kTrainWhistle, kKettle, kChuff, kSteam,
            kTypeKey, kMarginBell, kCoin, kPutt, kThump, kCarriage, kCrank, kKlaxon, kRev, kSpin, kBang, kSlosh, kTsi, kThunder, kRain, kUmp, kBeep, kFactoryWhistle,
            kCuckoo, kTit, kBlackbird, kFinch, kOwl, kMoo, kBaa, kOink, kHowl, kHowlBack, kRooster, kFire, kMatch,
            kShoe, kHeel, kCrowd, kGlide, kToePick,
            kBling, kBlong, kAnnouncer, kStarter, kBigIdle, kGreatBell, kMiddleBell, kSmallBell,
            kWave, kWind, kGull, kFoghorn, kCup, kGlass, kTalk, kCricket, kFrog, kNeedle,
            kClave, kCastanet, kCowbell, kCongaLow, kCongaHigh, kGuiro, kMaraca, kSnare, kTraps };  // (from kClave on the dance's hand percussion: dances.h)

// at and len in beats while it is written, the engine puts seconds into len. level 1: as loud as it is meant to be over the band. near: 0 far .. 1.
struct Sound { Trap what = kTick; double at = 0, len = 0.1, level = 1, near = 1; };

class TrapTable {
 public:
  explicit TrapTable(uint64_t seed) : rng_(seed) {
    // Hz, s to 1/e, share. Wood dies in hundredths of a second; bronze and steel ring, the higher partials shorter.
    make(kTick, {{1090, 0.040, 1}, {2790, 0.013, 0.5}, {4400, 0.007, 0.25}}, 0.0004, 0.46);
    make(kTock, {{820, 0.050, 1}, {2110, 0.016, 0.45}, {3350, 0.008, 0.2}}, 0.0005, 0.46);
    make(kEngineBell, {{311, 1.5, 0.35}, {622, 1.1, 0.8}, {741, 0.8, 0.55}, {930, 0.5, 0.3}, {1250, 0.6, 0.7}, {1665, 0.3, 0.35}, {1875, 0.28, 0.3}, {2620, 0.18, 0.25}, {3500, 0.1, 0.15}}, 0.0006, 0.15);
    make(kPhoneRing, {{1318, 0.30, 1}, {3420, 0.12, 0.6}, {6150, 0.05, 0.3}, {1568, 0.28, 1}, {4070, 0.11, 0.6}, {7300, 0.04, 0.3}}, 0.0002, 0.085);
    make(kAlarmRing, {{2093, 0.16, 1}, {5300, 0.06, 0.7}, {9100, 0.03, 0.35}, {2217, 0.15, 1}, {5650, 0.06, 0.6}, {9700, 0.03, 0.3}}, 0.00015, 0.075);
    make(kRailJoint, {{74, 0.055, 1.5}, {172, 0.035, 1}, {415, 0.020, 0.6}, {910, 0.011, 0.35}, {1900, 0.006, 0.2}}, 0.0015, 0.5);
    make(kDrop, {{980, 0.032, 1}}, 0.0008, 0.5);
    make(kTypeKey, {{390, 0.012, 0.7}, {1240, 0.009, 0.8}, {2350, 0.006, 1}, {4600, 0.003, 0.6}}, 0.0003, 0.85);
    make(kMarginBell, {{2489, 0.42, 1}, {2502, 0.36, 0.5}, {6720, 0.12, 0.5}, {11900, 0.05, 0.2}}, 0.00015, 0.2);
    make(kCoin, {{415, 0.030, 0.35}, {1930, 0.022, 0.5}, {3870, 0.034, 1}, {6480, 0.020, 0.6}}, 0.0002, 0.45);
    make(kPutt, {{92, 0.028, 1.4}, {205, 0.020, 1}, {430, 0.011, 0.8}, {860, 0.006, 0.45}}, 0.0022, 0.9);
    make(kThump, {{61, 0.060, 1.4}, {128, 0.040, 1}, {251, 0.022, 0.6}, {520, 0.010, 0.3}}, 0.004, 0.9);
    make(kCarriage, {{640, 0.008, 0.5}, {1720, 0.006, 1}, {3350, 0.004, 0.7}}, 0.0003, 0.3);
    make(kCrank, {{255, 0.022, 1}, {615, 0.015, 0.8}, {1370, 0.009, 0.6}, {2700, 0.005, 0.3}}, 0.0008, 0.3);
    make(kKlaxon, {{455, 0.0030, 0.7}, {930, 0.0032, 1}, {1610, 0.0026, 0.8}, {2700, 0.0016, 0.5}}, 0.0005, 0.168);
    make(kRev, {{88, 0.012, 1.3}, {176, 0.010, 1}, {395, 0.006, 0.8}, {820, 0.003, 0.5}, {1650, 0.0015, 0.3}}, 0.0016, 0.3);
    make(kSpin, {{310, 0.004, 0.5}, {640, 0.004, 0.7}, {1150, 0.003, 0.6}, {54, 0.050, 1.4}, {118, 0.035, 1}, {236, 0.020, 0.7}}, 0.0006, 0.12);
    make(kRain, {{610, 0.012, 0.5}, {1130, 0.010, 0.8}, {1870, 0.008, 1}, {2740, 0.006, 1}, {3900, 0.005, 0.8}, {5600, 0.004, 0.6}}, 0.0002, 0.193);
    make(kFire, {{820, 0.005, 0.8}, {1650, 0.004, 1}, {2900, 0.003, 1}, {4700, 0.0022, 0.8}, {7300, 0.0015, 0.5}}, 0.0002, 0.35);
    make(kShoe, {{118, 0.022, 1.2}, {265, 0.016, 1}, {620, 0.010, 0.8}, {1450, 0.005, 0.4}}, 0.0012, 1);
    make(kHeel, {{640, 0.012, 0.5}, {1720, 0.014, 1}, {2950, 0.009, 0.8}, {5200, 0.004, 0.4}}, 0.00025, 0.99);
    make(kCrowd, {{130, 0.022, 1.2}, {290, 0.016, 1}, {660, 0.011, 0.7}, {1650, 0.010, 1}, {2850, 0.007, 0.8}, {4700, 0.004, 0.4}}, 0.0005, 0.3);
    make(kToePick, {{210, 0.020, 0.8}, {1380, 0.045, 0.8}, {3270, 0.030, 1}, {5900, 0.012, 0.5}}, 0.0003, 0.35);
    make(kClave, {{2510, 0.030, 1}, {6300, 0.008, 0.3}}, 0.0002, 0.35);
    make(kCastanet, {{1180, 0.009, 0.5}, {2350, 0.010, 1}, {3900, 0.006, 0.7}}, 0.0002, 0.85);
    make(kCowbell, {{562, 0.075, 0.8}, {845, 0.085, 1}, {1490, 0.040, 0.4}, {2620, 0.025, 0.4}, {4100, 0.012, 0.2}}, 0.0005, 0.2);
    make(kCongaLow, {{175, 0.130, 1}, {372, 0.050, 0.5}, {560, 0.030, 0.35}, {1100, 0.008, 0.2}}, 0.0014, 0.52);
    make(kCongaHigh, {{312, 0.080, 1}, {655, 0.032, 0.55}, {985, 0.020, 0.4}, {1900, 0.006, 0.25}}, 0.0010, 0.35);
    make(kGuiro, {{1950, 0.006, 0.7}, {3400, 0.005, 1}, {5200, 0.003, 0.5}}, 0.0002, 0.22);
    make(kBling, {{830.6, 0.90, 1}, {2292, 0.25, 0.35}, {4490, 0.09, 0.2}}, 0.0008, 0.22);  // (a bar struck in its middle: 1, 2.76, 5.4)
    make(kBlong, {{554.4, 1.20, 1}, {1530, 0.35, 0.35}, {2990, 0.12, 0.2}}, 0.0010, 0.26);
    make(kStarter, {{480, 0.004, 0.6}, {1020, 0.004, 1}, {1900, 0.003, 0.8}, {3100, 0.002, 0.5}}, 0.0004, 0.11);
    make(kBigIdle, {{58, 0.030, 1.5}, {117, 0.022, 1.2}, {240, 0.012, 0.9}, {520, 0.006, 0.6}, {1150, 0.003, 0.3}}, 0.0022, 0.23);
    make(kCup, {{1840, 0.030, 0.6}, {3270, 0.040, 1}, {5150, 0.022, 0.7}, {7900, 0.010, 0.4}}, 0.0002, 0.5);
    make(kGlass, {{2093, 0.22, 0.7}, {3322, 0.30, 1}, {5600, 0.12, 0.5}, {8300, 0.05, 0.3}}, 0.0002, 0.14);
    make(kNeedle, {{700, 0.0015, 0.6}, {1900, 0.0010, 1}, {4200, 0.0006, 1}}, 0.0002, 0.8);
    // A church bell: hum, prime, minor third, fifth, nominal and above, tuned as founders do; each higher partial dies sooner.
    const auto bell = [&](Trap t, double prime, double gain) {
      std::vector<Mode> m;
      static constexpr double kPartial[9] = {0.5, 1, 1.189, 1.5, 2, 2.52, 3.01, 4.17, 5.43}, kShare[9] = {0.45, 0.7, 0.75, 0.3, 1, 0.45, 0.4, 0.3, 0.2};
      for (int k = 0; k < 9; ++k) m.push_back({prime * kPartial[k], 5.5 * std::pow(kPartial[k] * prime / 140, -0.95), kShare[k]});
      make(t, std::move(m), 0.0009, gain);
    };
    bell(kGreatBell, 277.2, 0.16), bell(kMiddleBell, 349.2, 0.15), bell(kSmallBell, 415.3, 0.14);
    make(kUmp, {{285, 0.018, 0.8}, {690, 0.012, 1}, {1540, 0.008, 0.7}, {2900, 0.004, 0.4}}, 0.0004, 0.2);
  }

  void start(const Sound& s) {  // (s.len in seconds)
    Playing& p = on_[size_t(s.what)];
    p.left = s.len, p.age = 0, p.now = s, p.live = true, p.quiet = 0;
    if (p.hold < 1 && isStruck(s.what)) { for (State& m : p.modes) m.re *= p.hold, m.im *= p.hold; p.hold = 1; }  // (what still rang goes on from there)
    p.hushed = false;
    if (isStruck(s.what) && !rings(s.what)) hit(p, s.level * (1 + 0.12 * rng_.sym()), 0);
    if (s.what == kRailJoint) p.second = 0.085;  // (the bogie's other axle, 2.4 m behind at 100 km/h)
    if (s.what == kShoe) p.second = 0.075 + 0.02 * rng_.sym();  // (the sole follows the heel)
    if (s.what == kCrowd && walkers_[0].pace == 0) for (Walker& w : walkers_) w = {0.45 + 0.17 * rng_.unit(), 0.6 * rng_.unit(), rng_.unit(), 0.3 + 0.7 * rng_.unit()};
    if (s.what == kCup) p.second = 0.06 + 0.02 * rng_.sym();      // (it settles)
    if (s.what == kGull || s.what == kCricket || s.what == kFrog) p.clapper = rng_.sym();
    if (s.what == kTalk && talkers_[0].hz == 0) for (Talker& v : talkers_) v.hz = 105 * std::exp2(1.2 * rng_.unit()), v.level = 0.4 + 0.6 * rng_.unit();
    if (s.what == kTypeKey) p.second = 0.055;    // (the key comes back up)
    if (rings(s.what)) p.clapper = 0;
    if (s.what >= kCuckoo && s.what <= kRooster) p.clapper = rng_.sym(), p.count = int(rng_.next() & 7);  // (not twice the same)
    if (s.what == kAnnouncer) p.clapper = 0, p.count = -1;
    if (turns(s.what)) p.turn = 0, p.count = 0, p.ends = s.what == kCarriage;
  }
  // All of it ends within a second or two, a bell's ring and the wind's last breath too: only a song's own ending lets them die away in their own time.
  void stop() { for (auto& p : on_) p.left = 0, p.second = 0, p.hushed = p.live; }

  void render(float* out, int n) {  // (n <= 64)
    float far[64] = {};
    std::fill(out, out + n, 0.0f);
    for (int k = 0; k < kTraps; ++k) {
      Playing& p = on_[size_t(k)];
      if (!p.live) continue;
      float x[64] = {};
      if (isStruck(Trap(k)) || turns(Trap(k))) struck(p, Trap(k), x, n);
      else if (k == kTrainWhistle || k == kKettle || k == kFactoryWhistle || k == kFoghorn) blown(p, Trap(k), x, n);
      else if (k >= kBang && k <= kThunder) rushing(p, Trap(k), x, n);
      else if (k == kTalk) talk(p, x, n);
      else if (k == kNeedle) needle(p, x, n);
      else if (k == kCrowd) crowd(p, x, n);
      else if (k == kMatch || k == kWave || k == kWind || k == kGlide || k == kMaraca || k == kSnare) rushing(p, Trap(k), x, n);
      else if ((k >= kCuckoo && k <= kOwl) || k == kCricket) bird(p, Trap(k), x, n);
      else if ((k >= kMoo && k <= kRooster) || k == kAnnouncer || k == kGull || k == kFrog) beast(p, Trap(k), x, n);
      else if (k == kFire) fire(p, x, n);
      else if (k == kRain) rain(p, x, n);
      else if (k == kUmp) ump(p, x, n);
      else if (k == kBeep) beep(p, x, n);
      else steam(p, Trap(k), x, n);
      if (!turns(Trap(k))) p.age += n / kFs, p.left -= n / kFs;  // (a wheel keeps its own)
      if (p.hushed || p.hold < 1) {
        const double to = p.hushed ? 0 : 1, soon = 1 - std::exp(-1 / ((p.hushed ? 0.3 : 0.01) * kFs));
        for (int i = 0; i < n; ++i) p.hold += soon * (to - p.hold), x[i] *= float(p.hold);
        if (!p.hushed && p.hold > 0.9999) p.hold = 1;
      }
      if (k >= kTypeKey)  // (blows that all push one way have a mean; the air has none)
        for (int i = 0; i < n; ++i) p.mean += 0.0026 * (x[i] - p.mean), x[i] -= float(p.mean);
      double most = 0;
      // (12 dB and the air's highs lost on the way from the farthest)
      const double close = p.now.near, soft = 0.25 + 0.75 * close, dull = 1 - std::exp(-2 * M_PI * (1100 + 9000 * close * close) / kFs);
      for (int i = 0; i < n; ++i) {
        p.air[0] += dull * (soft * x[i] - p.air[0]), p.air[1] += dull * (p.air[0] - p.air[1]);
        most = std::max(most, std::fabs(p.air[1]));
        out[i] += float(p.air[1] * close), far[i] += float(p.air[1] * (1 - close));
      }
      p.quiet = p.left <= 0 && p.second <= 0 && most < 1e-5 ? p.quiet + n / kFs : 0;
      if (p.hushed && p.hold < 1e-5) {
        for (State& m : p.modes) m.re = m.im = 0;
        p.z = {}, p.pressure = p.low = p.mean = 0, p.air[0] = p.air[1] = p.band[0] = p.band[1] = 0, p.at = 1e9, p.live = p.hushed = false, p.hold = 1;
      }
      if (p.quiet > 0.05) p.live = false;
    }
    for (int i = 0; i < n; ++i) {
      float v = far[i];
      for (auto& w : ways_) {
        float& z = w.past[w.at];
        const float y = z - 0.62f * v;
        z = v + 0.62f * y, v = y, w.at = w.at + 1 == w.past.size() ? 0 : w.at + 1;
      }
      out[i] += v;
    }
  }

 private:
  static constexpr double kFs = 48000;
  struct Mode { double hz, decay, share; };
  struct State { double c = 1, s = 0, g = 0, re = 0, im = 0; };
  struct Object { std::vector<Mode> modes; double touch = 0.0005, gain = 1; };
  struct Playing {
    Sound now;
    bool live = false;
    double left = 0, age = 0, quiet = 0, second = 0, clapper = 0;
    int side = 0;
    double push = 0, at = 1e9;  // (the blow: how hard, s since)
    std::vector<State> modes;
    std::array<std::array<double, 2>, 4> z{};  // (the blown notes)
    double pressure = 0, air[2] = {}, band[2] = {}, low = 0, wobble = 0;
    double turn = 0;  // (a wheel's way to its next tooth; a tone's phase)
    double mean = 0;
    int count = 0;
    bool ends = false;
    bool hushed = false;  // (a hand is laid on it: hold, how much is left, goes to nothing)
    double hold = 1;
    std::array<double, 3> aim{};
  };
  struct Way { std::vector<float> past; size_t at = 0; explicit Way(double s) : past(size_t(s * kFs)) {} };
  std::array<Way, 4> ways_{Way(0.0793), Way(0.0531), Way(0.0367), Way(0.0229)};
  std::array<Object, kTraps> objects_;
  std::array<Playing, kTraps> on_;
  struct Walker { double pace = 0, next = 0, heel = 0, weight = 0; };  // (s a step, s to the next, 0 a soft sole .. 1 a high heel, how heavy)
  std::array<Walker, 14> walkers_;
  struct Talker { double hz = 0, level = 0, next = 0, tone = 0, now = 0, turn = 0, loud = 0; bool on = false; std::array<double, 2> to{}, f{}; std::array<std::array<double, 2>, 2> z{}; };
  std::array<Talker, 5> talkers_;
  pajupilli::Rng rng_;

  static bool rings(Trap t) { return t == kPhoneRing || t == kAlarmRing; }
  static bool turns(Trap t) { return (t >= kCarriage && t <= kSpin) || t == kGuiro || t == kStarter || t == kBigIdle; }
  static bool isStruck(Trap t) { return t <= kDrop || (t >= kTypeKey && t <= kThump) || t == kShoe || t == kHeel || t == kToePick || t == kBling || t == kBlong || (t >= kGreatBell && t <= kSmallBell) || t == kCup || t == kGlass || (t >= kClave && t <= kCongaHigh); }
  void make(Trap t, std::vector<Mode> modes, double touch, double gain) {
    on_[size_t(t)].modes.resize(modes.size());
    for (size_t m = 0; m < modes.size(); ++m) {
      State& s = on_[size_t(t)].modes[m];
      const double w = 2 * M_PI * modes[m].hz / kFs, r = std::exp(-1 / (modes[m].decay * kFs));
      s.c = r * std::cos(w), s.s = r * std::sin(w), s.g = modes[m].share;
    }
    objects_[size_t(t)] = {std::move(modes), touch, gain};
  }
  // The gong the clapper is at: the first or the second half of the modes.
  void hit(Playing& p, double hard, int side) { p.push = hard, p.at = 0, p.side = side; }

  // A wheel's speed (p.pressure, 0 .. 1) follows what drives it through its inertia; every tooth that passes is a blow.
  void turn(Playing& p, Trap t, double dt) {
    const bool on = p.left > 0;
    const double age = p.age, part = age / std::max(1e-3, p.now.len);
    double to = on, up = 0.02, down = 0.02, rate = 0, hard = 1;
    switch (t) {
      case kCarriage: rate = 46 * (1 - 0.35 * std::min(1.0, part)), hard = 0.6 + 0.4 * part; break;
      case kGuiro: rate = 30 + 38 * part + 45 * (p.now.len < 0.2), hard = 0.5 + 0.5 * std::min(1.0, part); break;
      case kStarter: rate = 560 * p.pressure * (0.74 + 0.26 * std::sin(2 * M_PI * 5.2 * age)), up = 0.05, down = 0.06, hard = 0.7 + 0.3 * std::sin(2 * M_PI * 5.2 * age); break;  // (its whine sinks into every compression)
      case kBigIdle: {  // (it catches with a roar, falls back, and turns over unevenly)
        static constexpr double kFires[8] = {1, 0.55, 0.9, 0.7, 0.45, 1, 0.6, 0.85};  // (two banks of four, crossed: never an even row in one pipe)
        to = !on ? 0 : age < 0.45 ? 1 : 0.24 + 0.07 * std::sin(2 * M_PI * 1.3 * age), up = 0.10, down = 0.28, rate = 175 * p.pressure, hard = kFires[p.count & 7] * (0.7 + 0.5 * p.pressure);
        break;
      }
      case kCrank: rate = 17 * (0.62 + 0.38 * std::sin(2 * M_PI * 2.3 * age)), hard = 0.5 + 0.5 * rate / 17; break;  // (heavy over each compression)
      case kKlaxon: to = !on ? 0 : part < 0.24 ? 0.55 : part < 0.72 ? 1 : 0.42, up = 0.05, down = 0.10, rate = 430 * p.pressure, hard = std::min(1.0, 2 * p.pressure); break;  // ah-OO-ga
      case kRev: to = !on ? 0.05 : part < 0.22 ? 0.55 : part < 0.42 ? 0.15 : part < 0.88 ? 1 : 0.2, up = 0.16, down = 0.22, rate = 32 + 205 * p.pressure, hard = 0.35 + 0.65 * p.pressure; break;
      default: up = p.now.len / 2.6, down = 0.5, rate = 580 * p.pressure, hard = 0.25 + 0.75 * p.pressure; break;
    }
    p.pressure += (to - p.pressure) * dt / (to > p.pressure ? up : down);
    p.low += (double(on || t == kKlaxon || t == kSpin) - p.low) * dt / 0.02;
    if (t == kSpin && !on) hard *= std::min(1.0, 6 * p.pressure);
    if (p.ends && !on) return p.ends = false, hit(p, 2.2 * p.now.level, 0);  // (the carriage at its stop)
    if ((p.turn += rate * dt) < 1 || p.low < 0.02 || rate < 4) return;
    p.turn -= 1, ++p.count;
    const bool load = t == kSpin && p.count % 44 == 0;  // (the washing on one side: a blow once a turn, with the square of the speed)
    const double uneven = t == kRev ? 0.16 * (p.count & 1) + 0.12 * rng_.sym() : 0.05 * rng_.sym();
    hit(p, p.now.level * p.low * (load ? 6 * p.pressure * p.pressure : hard * (1 + uneven)), load);
  }

  void struck(Playing& p, Trap t, float* x, int n) {
    const Object& o = objects_[size_t(t)];
    const double dt = 1 / kFs, scale = 2 / (o.touch * kFs);  // (the same impulse however long the touch)
    const size_t half = p.modes.size() / 2;
    // (a bell set's coil runs on the line's 20 Hz: each gong is hit 20 times a second; an alarm clock's spring gives 11 and slows down)
    const double period = t == kPhoneRing ? 0.025 : 0.045 * (1 + 0.15 * std::min(1.0, p.age / 3));
    for (int i = 0; i < n; ++i) {
      if (rings(t) && p.left - i * dt > 0 && (p.clapper -= dt) <= 0) p.clapper += period * (1 + 0.03 * rng_.sym()), hit(p, p.now.level * (1 + 0.15 * rng_.sym()), p.side ^ 1);
      if (p.second > 0 && (p.second -= dt) <= 0) hit(p, (t == kTypeKey ? 0.3 : t == kShoe ? 0.45 : 0.7) * p.now.level, 0);
      if (turns(t)) turn(p, t, dt), p.age += dt, p.left -= dt;
      double f = 0;
      if (p.at < o.touch) f = p.push * scale * 0.5 * (1 - std::cos(2 * M_PI * p.at / o.touch)), p.at += dt;
      double y = 0;
      for (size_t m = 0; m < p.modes.size(); ++m) {
        State& s = p.modes[m];
        const double in = !(rings(t) || t == kSpin) || (m >= half) == (p.side == 1) ? f * s.g : 0;
        double c = s.c, q = s.s;
        if (t == kDrop) {  // (the bubble rises: its pitch by half in 40 ms)
          const double w = 2 * M_PI * o.modes[m].hz * (1 + 0.5 * std::min(1.0, p.age / 0.04)) / kFs, r = std::hypot(c, q);
          c = r * std::cos(w), q = r * std::sin(w);
        }
        const double re = c * s.re - q * s.im + in;
        s.im = q * s.re + c * s.im, s.re = re, y += s.im;
      }
      x[i] = float(o.gain * y);
    }
  }

  // dz/dt = (growth (a - |z|^2) + i w) z + turbulence, a the steam over what is needed to sound.
  void blown(Playing& p, Trap t, float* x, int n) {
    const bool train = t != kKettle;
    // The chime: D flat, F, A flat, B flat, the tune's own first chord. The kettle: one note, climbing as it boils.
    static constexpr double kChime[4] = {554.4 / 2, 698.5 / 2, 830.6 / 2, 932.3 / 2};
    static constexpr double kFactory[4] = {207.7, 209.1, 415.3, 311.1};  // (one great pipe and its neighbours, over the roofs)
    static constexpr double kFog[4] = {103.8, 104.3, 207.7, 155.6};
    const double dt = n / kFs, to = p.left > 0 ? train ? 1 : std::min(1.0, 0.15 + p.age / std::max(0.5, 0.7 * p.now.len)) : 0;
    p.pressure += (1 - std::exp(-dt / (p.left > 0 ? train ? 0.09 : 0.15 : 0.11))) * (to - p.pressure);
    p.wobble += -dt / 0.2 * p.wobble + std::sqrt(2 * dt / 0.2) * 1.732 * rng_.sym();  // (rms 1)
    const double a = p.pressure - 0.12, grow = train ? 70 : 60;
    const int notes = train ? 4 : 1;
    double c[4], s[4];
    for (int k = 0; k < notes; ++k) {
      const double hz = train ? (t == kFactoryWhistle ? kFactory : t == kFoghorn ? kFog : kChime)[k] * std::exp2((-1.6 * (1 - p.pressure) + 0.04 * p.wobble) / 12) : 1480 * std::exp2((-9 * (1 - p.pressure) + 0.15 * p.wobble) / 12);
      c[k] = std::cos(2 * M_PI * hz / kFs), s[k] = std::sin(2 * M_PI * hz / kFs);
    }
    const double gain = p.now.level * (t == kFoghorn ? 0.2 : train ? 0.085 : 0.078), hiss = std::max(0.0, p.pressure);
    for (int i = 0; i < n; ++i) {
      const double w = rng_.sym();
      double y = 0;
      for (int k = 0; k < notes; ++k) {
        auto& z = p.z[size_t(k)];
        const double g = 1 + grow / kFs * (a - (z[0] * z[0] + z[1] * z[1])), re = g * (c[k] * z[0] - s[k] * z[1]) + 0.002 * hiss * w;
        z[1] = g * (s[k] * z[0] + c[k] * z[1]), z[0] = re;
        y += re + (train ? 0.45 : 0.1) * re * (4 * re * re - 3 * hiss * hiss);  // (stopped pipes: the third partial)
      }
      p.low += 0.35 * (w - p.low);
      x[i] = float(gain * (y + (train ? 0.10 : 0.16) * hiss * p.low));
    }
    if (p.pressure < 1e-3 && p.left <= 0) for (auto& z : p.z) z = {};
  }

  // Air or water let go: turbulence between a floor and a height that falls with the pressure.
  void rushing(Playing& p, Trap t, float* x, int n) {
    const double dt = 1 / kFs;
    for (int i = 0; i < n; ++i) {
      const double age = p.age + i * dt, w = rng_.sym(), part = std::clamp(age / std::max(1e-3, p.now.len), 0.0, 1.0);
      double to = 0, up = 0.001, down = 0.05, high = 6000, low = 60, gain = 1, shake = 1;
      switch (t) {
        case kBang: to = age < 0.003, up = 0.0007, down = 0.045, high = 350 + 5000 * p.pressure, low = 55, gain = 2.2; break;
        case kSlosh:  // (lifted, thrown, and full of bubbles)
          p.wobble += dt / 0.012 * (6 * w - p.wobble);
          to = 0.5 - 0.5 * std::cos(2 * M_PI * std::pow(part, 0.7)), up = down = 0.015, high = 420 + 1300 * p.pressure, low = 260, gain = 1.3, shake = std::fabs(0.4 + 2.5 * p.wobble); break;
        case kTsi: to = age < 0.004, up = 0.001, down = 0.042, high = 9000, low = 3600, gain = 0.8; break;
        case kWave:
          p.wobble += dt / 0.10 * (3 * w - p.wobble);
          to = part < 0.42 ? std::pow(part / 0.42, 2) : std::pow(std::max(0.0, 1 - (part - 0.42) / 0.58), 1.6), up = 0.05, down = 0.10, high = 500 + 3800 * p.pressure * p.pressure, low = 170, gain = 0.5, shake = 1 + 0.8 * p.wobble; break;
        case kWind:
          p.wobble += -dt / 0.5 * p.wobble + std::sqrt(2 * dt / 0.5) * 1.732 * w;
          to = std::sin(M_PI * part), up = down = 0.25, high = 380 * std::exp2(0.7 * std::clamp(p.wobble, -2.0, 2.0)) , low = 0.55 * high, gain = 1.3, shake = std::clamp(1 + 0.35 * p.wobble, 0.2, 2.0); break;
        case kGlide:  // (the edge bites, runs and lets go)
          to = std::sin(M_PI * std::pow(part, 0.6)), up = down = 0.03, high = 2300 + 2600 * part, low = 900 + 900 * part, gain = 0.68, shake = 1 + 0.5 * w; break;
        case kMaraca: to = age < 0.008, up = 0.006, down = 0.022, high = 8000, low = 3000, gain = 1.3; break;
        case kSnare: {
          const bool roll = p.now.len > 0.15;
          to = roll ? (part < 1) * (0.25 + 0.75 * part) * (0.45 + 0.55 * (std::fmod(age * 27, 1) < 0.35)) : age < 0.003, up = 0.0015, down = roll ? 0.018 : 0.055, high = 6500, low = 260, gain = roll ? 0.3 : 0.5;
          break;
        }
        case kMatch: to = part < 0.25 ? 1 : part < 1 ? 0.22 : 0, up = 0.05, down = 0.12, high = 2500 + 4500 * p.pressure, low = 900, gain = 0.5, shake = part < 0.25 ? 0.4 + 1.2 * std::fabs(w) : 1; break;
        default:  // (a bolt is kilometres long: its parts arrive one after another)
          p.wobble += -dt / 0.09 * p.wobble + std::sqrt(2 * dt / 0.09) * 1.732 * w;
          to = part < 0.12, up = 0.08, down = 0.45 * p.now.len, high = 50 + 170 * p.pressure, low = 35, gain = 4.5, shake = 0.25 + 0.75 * std::min(3.0, p.wobble * p.wobble); break;
      }
      p.pressure += (to - p.pressure) * dt / (to > p.pressure ? up : down);
      p.clapper += (shake - p.clapper) * dt / 0.004;
      const double k = 1 - std::exp(-2 * M_PI * high / kFs), v = t == kThunder ? rng_.sym() : w;
      p.band[0] += k * (v - p.band[0]), p.band[1] += k * (p.band[0] - p.band[1]);
      p.low += (1 - std::exp(-2 * M_PI * low / kFs)) * (p.band[1] - p.low);
      x[i] = float(gain * p.now.level * p.pressure * p.clapper * (p.band[1] - p.low));
    }
  }

  // The level is how hard it rains; it changes slowly, also from one rain to the next.
  void rain(Playing& p, float* x, int n) {
    const Object& o = objects_[kRain];
    const double dt = 1 / kFs;
    p.pressure += (1 - std::exp(-n * dt / 0.5)) * ((p.left > 0 ? p.now.level : 0) - p.pressure);
    const double hard = p.pressure, chance = (7 * hard + 420 * hard * hard * hard) * dt;
    for (int i = 0; i < n; ++i) {
      if (rng_.unit() < chance) {
        const double u = rng_.unit(), size = 0.12 + 0.88 * u * u * u;
        for (State& s : p.modes) s.re += size * rng_.unit() * s.g;
      }
      double y = 0;
      for (State& s : p.modes) {
        const double re = s.c * s.re - s.s * s.im;
        s.im = s.s * s.re + s.c * s.im, s.re = re, y += s.im;
      }
      const double w = rng_.sym();
      p.band[0] += 0.45 * (w - p.band[0]), p.low += 0.11 * (p.band[0] - p.low);
      x[i] = float(o.gain * y + 0.05 * hard * hard * (p.band[0] - p.low));
    }
  }

  void fire(Playing& p, float* x, int n) {
    const Object& o = objects_[kFire];
    const double dt = 1 / kFs;
    p.pressure += (1 - std::exp(-n * dt / 0.6)) * ((p.left > 0 ? p.now.level : 0) - p.pressure);
    p.wobble += -n * dt / 0.07 * p.wobble + std::sqrt(2 * n * dt / 0.07) * 1.732 * rng_.sym();  // (the flames' flutter)
    for (int i = 0; i < n; ++i) {
      p.turn -= p.turn * dt / 0.10;
      if (rng_.unit() < p.pressure * (4 + 55 * p.turn) * dt) {
        const double u = rng_.unit(), size = 0.08 + 1.5 * u * u * u * u;
        for (State& s : p.modes) s.re += size * rng_.unit() * s.g;
        p.turn = std::min(1.0, p.turn + 0.45 * rng_.unit());
      }
      double y = 0;
      for (State& s : p.modes) {
        const double re = s.c * s.re - s.s * s.im;
        s.im = s.s * s.re + s.c * s.im, s.re = re, y += s.im;
      }
      p.clapper += (std::fabs(1 + 0.6 * p.wobble) - p.clapper) * dt / 0.01;
      p.band[0] += 0.035 * (rng_.sym() - p.band[0]), p.band[1] += 0.035 * (p.band[0] - p.band[1]), p.low += 0.006 * (p.band[1] - p.low);
      x[i] = float(o.gain * y + 0.45 * p.pressure * p.clapper * (p.band[1] - p.low));
    }
  }

  // Where a phrase is at part 0 .. 1 of its notes {from, to, Hz at the beginning, at the end}: the pitch, and whether it sounds.
  struct Syllable { double from, to, hz, end; };
  template <size_t N> static bool sounds(const Syllable (&all)[N], double part, double& hz) {
    for (const Syllable& s : all) if (part >= s.from && part < s.to) return hz = s.hz * std::pow(s.end / s.hz, (part - s.from) / (s.to - s.from)), true;
    return false;
  }

  void bird(Playing& p, Trap t, float* x, int n) {
    static constexpr Syllable kCuck[] = {{0, 0.30, 720, 690}, {0.44, 1, 556, 550}};  // (F, D flat: a cuckoo's own third, and the tune's)
    static constexpr Syllable kHoo[] = {{0, 0.22, 372, 360}, {0.42, 0.50, 372, 368}, {0.56, 1, 382, 350}};
    static constexpr double kFlute[8] = {1660, 2090, 1865, 2490, 2217, 1560, 2350, 1976};
    const double dt = 1 / kFs, own = 1 + 0.03 * p.clapper * (t != kCuckoo);
    for (int i = 0; i < n; ++i) {
      const double age = p.age + i * dt, part = age / std::max(1e-3, p.now.len);
      double hz = 0, loud = 1, quick = 0.006;
      bool on = p.left - i * dt > 0;
      switch (t) {
        case kCuckoo: on = on && sounds(kCuck, part, hz), quick = 0.018; break;
        case kOwl: on = on && sounds(kHoo, part, hz), quick = 0.035; break;
        case kCricket: {
          const double at = std::fmod(age * 2.6, 1) * 7;  // (three strokes, then a rest)
          hz = 3700, on = on && at < 3 && at - std::floor(at) < 0.55, loud = 1.8, quick = 0.004;
          break;
        }
        case kTit: {  // (tea-cher, tea-cher)
          const double at = std::fmod(age / 0.30, 1);
          hz = at < 0.42 ? 4150 : 3150, on = on && (at < 0.36 || (at > 0.46 && at < 0.9)), loud = at < 0.42 ? 0.8 : 1;
          break;
        }
        case kBlackbird: {  // (slow flute notes sliding into each other, a twitter at the end)
          const double at = age / 0.17;
          const int k = int(at);
          const double in = at - k;
          hz = kFlute[(p.count + 3 * k) & 7] * (1 + 0.07 * std::sin(M_PI * in * (1 + (k & 1)))), on = on && in < 0.86;
          if (part > 0.8) hz = 3400 + 900 * std::sin(2 * M_PI * 23 * age), loud = 0.35;
          break;
        }
        default: {  // (a run down that gets faster, and a flourish)
          const double at = 7 * age + 4.5 * age * age, in = at - std::floor(at);
          hz = part < 0.8 ? (4300 - 1700 * part) * (1.12 - 0.3 * in) : 2500 + 1500 * std::sin(M_PI * (part - 0.8) * 5), on = on && (part > 0.8 || in < 0.62);
          break;
        }
      }
      if (hz > 0) p.wobble = p.wobble > 0 ? p.wobble + (hz * own - p.wobble) * dt / 0.004 : hz * own;
      p.pressure += (on * loud - p.pressure) * dt / quick;
      p.turn += p.wobble * dt, p.turn -= std::floor(p.turn);
      const double low = t == kOwl || t == kCuckoo, w = rng_.sym();
      p.low += 0.06 * (w - p.low);
      x[i] = float((low ? 0.20 : 0.11) * p.now.level * p.pressure * (std::sin(2 * M_PI * p.turn) + (low ? 0.10 : 0.05) * std::sin(4 * M_PI * p.turn) + (low ? 0.25 : 0.05) * p.low));
    }
    if (p.left <= 0 && p.pressure < 1e-4) p.wobble = 0;
  }

  void beast(Playing& p, Trap t, float* x, int n) {
    static constexpr Syllable kCock[] = {{0, 0.11, 520, 610}, {0.15, 0.25, 760, 800}, {0.28, 0.42, 700, 860}, {0.46, 1, 930, 610}};
    const double age = p.age, part = std::clamp(age / std::max(1e-3, p.now.len), 0.0, 1.0);
    const auto between = [](double a, double b, double x) { return a + (b - a) * std::clamp(x, 0.0, 1.0); };
    double hz = 100, breath = 0.05, rough = 0.01, loud = 1, quick = 0.03, gain = 1, f[3] = {500, 1500, 2500}, much[3] = {1, 0.6, 0.3};
    bool on = p.left > 0;
    switch (t) {
      case kMoo: {  // (mm - oo: the mouth opens, and closes a little)
        const double open = between(0, 1, (part - 0.15) / 0.3) - 0.4 * between(0, 1, (part - 0.75) / 0.25);
        hz = between(98, 142, part / 0.45) - between(0, 40, (part - 0.6) / 0.4), f[0] = 240 + 290 * open, f[1] = 640 + 330 * open, f[2] = 2200, much[1] = 0.15 + 0.6 * open, much[2] = 0.05 + 0.2 * open, loud = 0.35 + 0.65 * open, quick = 0.06, breath = 0.04, rough = 0.025, gain = 1.1;
        break;
      }
      case kBaa: {  // (m - eh-eh-eh-eh)
        const double open = between(0, 1, (part - 0.06) / 0.1), shake = std::sin(2 * M_PI * 8.5 * age);
        hz = between(395, 330, part) * (1 + 0.045 * shake * open), f[0] = 320 + 480 * open, f[1] = 1100 + 750 * open, f[2] = 2900, much[1] = 0.2 + 0.7 * open, much[2] = 0.6 * open, loud = (0.4 + 0.6 * open) * (1 - 0.42 * open * (0.5 - 0.5 * shake)), quick = 0.012, breath = 0.08, rough = 0.03, gain = 0.6;
        break;
      }
      case kOink: hz = between(78, 118, part), f[0] = between(330, 620, part), f[1] = between(950, 1900, part), f[2] = 2800, much[1] = 0.9, much[2] = 0.5, loud = part < 0.55 ? 0.75 : 1, breath = 0.8, rough = 0.22, quick = 0.02, gain = 1.3; break;
      case kHowl: case kHowlBack: {
        const double up = t == kHowl ? 1 : 1.189;
        hz = up * (part < 0.22 ? between(235, 415, std::pow(part / 0.22, 0.7)) : part < 0.72 ? 415 + 6 * std::sin(2 * M_PI * 3.1 * age) : 415 * std::exp2(-0.75 * std::pow((part - 0.72) / 0.28, 1.6)));
        f[0] = 1.12 * hz, f[1] = between(850, 1050, 2 * part), f[2] = 2500, much[1] = 0.18, much[2] = 0.05, loud = between(0.3, 1, part / 0.3) * between(1, 0.25, (part - 0.75) / 0.25), quick = 0.08, breath = 0.05, rough = 0.008, gain = 0.75;
        break;
      }
      case kGull: {
        static constexpr Syllable kKyow[] = {{0, 0.10, 900, 1500}, {0.10, 0.36, 1500, 980}, {0.44, 0.50, 950, 1350}, {0.50, 0.70, 1350, 930}, {0.76, 0.80, 950, 1250}, {0.80, 0.95, 1250, 900}};
        on = on && sounds(kKyow, part, hz), f[0] = 1600, f[1] = 2700, f[2] = 4100, much[1] = 0.8, much[2] = 0.4, breath = 0.12, rough = 0.03, quick = 0.014, gain = 0.27;
        break;
      }
      case kFrog: hz = 62 + 10 * part, f[0] = 420 + 260 * part, f[1] = 1250, f[2] = 2300, much[1] = 0.6, much[2] = 0.2, rough = 0.05, quick = 0.02, gain = 0.9; break;
      case kAnnouncer: {
        const int syllable = int(age * 5.1);
        if (syllable != p.count) p.count = syllable, p.aim = {290 + 480 * rng_.unit(), 850 + 1350 * rng_.unit(), rng_.unit()};
        for (size_t k = 0; k < 2; ++k) p.band[k] += (p.aim[k] - p.band[k]) * (p.band[k] <= 0 ? 1 : 1 - std::exp(-n / (0.03 * kFs)));
        const double in = age * 5.1 - syllable;
        on = on && in < 0.86 && p.aim[2] > 0.13;  // (a breath now and then)
        hz = 196 * (1 + 0.16 * (p.aim[2] - 0.5) - 0.12 * part), f[0] = p.band[0] + 180, f[1] = p.band[1], f[2] = 2650, much[0] = 0.8, much[1] = 1, much[2] = 0.7, quick = 0.018, breath = in < 0.15 ? 0.5 : 0.08, rough = 0.02, gain = 0.8;
        break;
      }
      default: on = on && sounds(kCock, part, hz), f[0] = 1050, f[1] = 2050, f[2] = 3300, much[1] = 0.9, much[2] = 0.6, breath = 0.10, rough = 0.03, quick = 0.012, gain = 0.45; break;
    }
    const double size = 1 + 0.05 * p.clapper;
    double c[3], q[3];
    for (int k = 0; k < 3; ++k) {
      const double w = 2 * M_PI * f[k] * size / kFs, wide = std::exp(-M_PI * (60 + 0.07 * f[k]) / kFs);
      c[k] = wide * std::cos(w), q[k] = wide * std::sin(w);
    }
    for (int i = 0; i < n; ++i) {
      p.pressure += (on * loud - p.pressure) / (quick * kFs);
      p.wobble += (hz * size - p.wobble) * (p.wobble <= 0 ? 1 : 1 / (0.012 * kFs));
      p.turn += p.wobble * (1 + p.low) / kFs;
      if (p.turn >= 1) p.turn -= 1, p.low = rough * rng_.sym();  // (each puff a little early or late)
      const double u = p.turn, w = rng_.sym(), flow = 6.75 * u * (2 - 3 * u) / 2.2, in = p.pressure * ((1 - 0.7 * breath) * flow + breath * w * (0.3 + 0.7 * u));
      double y = 0;
      for (int k = 0; k < 3; ++k) {
        auto& z = p.z[size_t(k)];
        const double re = c[k] * z[0] - q[k] * z[1] + in;
        z[1] = q[k] * z[0] + c[k] * z[1], z[0] = re, y += much[k] * z[1] * f[k] * 2.6e-5;
      }
      x[i] = float(0.35 * gain * p.now.level * y);
    }
    if (p.left <= 0 && p.pressure < 1e-4) p.wobble = 0;
  }

  void talk(Playing& p, float* x, int n) {
    const double dt = n / kFs;
    p.pressure += (1 - std::exp(-dt / 0.4)) * ((p.left > 0 ? p.now.level : 0) - p.pressure);
    for (Talker& v : talkers_) {
      if ((v.next -= dt) <= 0) {
        v.next = 0.12 + 0.12 * rng_.unit(), v.on = rng_.unit() < 0.68;
        v.to = {280 + 480 * rng_.unit(), 850 + 1300 * rng_.unit()}, v.tone = v.hz * (1 + 0.18 * rng_.sym());
      }
      double c[2], q[2];
      for (size_t k = 0; k < 2; ++k) {
        v.f[k] += (v.f[k] <= 0 ? 1 : 1 - std::exp(-dt / 0.03)) * (v.to[k] - v.f[k]);
        const double w = 2 * M_PI * v.f[k] / kFs, wide = std::exp(-M_PI * (70 + 0.07 * v.f[k]) / kFs);
        c[k] = wide * std::cos(w), q[k] = wide * std::sin(w);
      }
      v.now += (v.now <= 0 ? 1 : 1 - std::exp(-dt / 0.05)) * (v.tone - v.now);
      for (int i = 0; i < n; ++i) {
        v.loud += (v.on * v.level * p.pressure - v.loud) / (0.02 * kFs);
        v.turn += v.now / kFs, v.turn -= std::floor(v.turn);
        const double in = v.loud * (3 * v.turn * (2 - 3 * v.turn) + 0.12 * rng_.sym());
        double y = 0;
        for (size_t k = 0; k < 2; ++k) {
          auto& z = v.z[k];
          const double re = c[k] * z[0] - q[k] * z[1] + in;
          z[1] = q[k] * z[0] + c[k] * z[1], z[0] = re, y += z[1] * v.f[k] * (k ? 0.6 : 1) * 2.6e-5;
        }
        x[i] += float(0.3 * y);
      }
    }
  }

  void needle(Playing& p, float* x, int n) {
    const Object& o = objects_[kNeedle];
    const double dt = 1 / kFs;
    p.pressure += (1 - std::exp(-n * dt / 0.05)) * ((p.left > 0 ? p.now.level : 0) - p.pressure);
    if (p.count == 0 && p.age == 0) for (State& s : p.modes) s.re += 1.6 * p.now.level * s.g;  // (it drops)
    for (int i = 0; i < n; ++i) {
      double blow = 0;
      const double before = p.turn;
      if ((p.turn += dt * 78 / 60) >= 1) p.turn -= 1, blow = 0.4;
      if (before < 0.09 && p.turn >= 0.09) blow = 0.3;
      if (rng_.unit() < 16 * dt) { const double u = rng_.unit(); blow += 0.05 + 0.5 * u * u * u * u; }
      double y = 0;
      for (State& s : p.modes) {
        const double re = s.c * s.re - s.s * s.im + p.pressure * blow * s.g;
        s.im = s.s * s.re + s.c * s.im, s.re = re, y += s.im;
      }
      const double w = rng_.sym();
      p.band[0] += 0.4 * (w - p.band[0]), p.low += 0.08 * (p.band[0] - p.low);
      x[i] = float(o.gain * y + 0.022 * p.pressure * (1 + 0.3 * std::sin(2 * M_PI * p.turn)) * (p.band[0] - p.low));
    }
  }

  void crowd(Playing& p, float* x, int n) {
    const Object& o = objects_[kCrowd];
    const double dt = 1 / kFs;
    p.pressure += (1 - std::exp(-n * dt / 0.5)) * ((p.left > 0 ? p.now.level : 0) - p.pressure);
    for (Walker& w : walkers_)
      if ((w.next -= n * dt) <= 0) {
        w.next += w.pace * (1 + 0.04 * rng_.sym());
        for (size_t m = 0; m < p.modes.size(); ++m) p.modes[m].re += p.pressure * w.weight * p.modes[m].g * (m < 3 ? 1 - 0.8 * w.heel : 0.12 + 0.88 * w.heel) * (0.7 + 0.3 * rng_.sym());
      }
    for (int i = 0; i < n; ++i) {
      double y = 0;
      for (State& s : p.modes) {
        const double re = s.c * s.re - s.s * s.im;
        s.im = s.s * s.re + s.c * s.im, s.re = re, y += s.im;
      }
      x[i] = float(o.gain * y);
    }
  }

  void ump(Playing& p, float* x, int n) {
    const Object& o = objects_[kUmp];
    const double dt = 1 / kFs, scale = 2 / (o.touch * kFs);
    for (int i = 0; i < n; ++i) {
      const double age = p.age + i * dt;
      p.low += (std::exp(-age / 0.15) * (p.now.level > 0) - p.low) * dt / 0.0015;
      p.turn += (47 + 120 * std::exp(-age / 0.030)) * dt, p.turn -= std::floor(p.turn);
      const double y = std::tanh(2.6 * p.low * std::sin(2 * M_PI * p.turn));
      if ((y > 0.6) != (p.count & 1)) {  // (the lid leaves its lock, and falls back on it)
        p.count ^= 1;
        hit(p, p.low * (p.count & 1 ? 1 : 0.6) * (1 + 0.3 * rng_.sym()), 0);
      }
      double f = 0;
      if (p.at < o.touch) f = p.push * scale * 0.5 * (1 - std::cos(2 * M_PI * p.at / o.touch)), p.at += dt;
      double lid = 0;
      for (State& s : p.modes) {
        const double re = s.c * s.re - s.s * s.im + f * s.g;
        s.im = s.s * s.re + s.c * s.im, s.re = re, lid += s.im;
      }
      x[i] = float(p.now.level * (0.8 * y + o.gain * lid));
    }
  }

  void beep(Playing& p, float* x, int n) {
    for (int i = 0; i < n; ++i) {
      p.pressure += (double(p.left - i / kFs > 0) - p.pressure) / (0.004 * kFs);
      p.turn += 1661.2 / kFs, p.turn -= std::floor(p.turn);  // (A flat: the tune's dominant)
      x[i] = float(0.09 * p.now.level * p.pressure * (std::sin(2 * M_PI * p.turn) + 0.25 * std::sin(6 * M_PI * p.turn)));
    }
  }

  void steam(Playing& p, Trap t, float* x, int n) {
    const bool chuff = t == kChuff;
    const double dt = 1 / kFs;
    for (int i = 0; i < n; ++i) {
      // The cylinder empties: a few thousandths to open, then an exponential fall. The other: a valve open for its length.
      const double age = p.age + i * dt;
      const double to = chuff ? age < 0.012 ? 1 : 0 : p.left - i * dt > 0 ? 1 : 0;
      p.pressure += (to - p.pressure) * dt / (to > p.pressure ? chuff ? 0.004 : 0.03 : chuff ? 0.045 + 0.02 * p.now.level : 0.12);
      const double hz = chuff ? 330 + 900 * p.pressure : 3200, w = rng_.sym() * p.pressure;
      // (the chimney's lowest resonance under the jet's own band: a leaky integrator after another)
      const double k = 1 - std::exp(-2 * M_PI * hz / kFs);
      p.band[0] += k * (w - p.band[0]), p.band[1] += k * (p.band[0] - p.band[1]);
      p.low += (chuff ? 0.012 : 0.10) * (p.band[1] - p.low);
      x[i] = float(p.now.level * (chuff ? 2.0 : 0.13) * (p.band[1] - p.low));
    }
  }
};

}  // namespace swing
