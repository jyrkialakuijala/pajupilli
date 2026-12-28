// What kind of song it is, before a note of it: how much energy (0 a ballad .. 1 fast), how much humour (0 serious .. 1 joking), and where it takes
// place. The first two decide how the band plays (mannerOf); the place gives the sounds of everyday life that open the song and come back in
// it (scenes.h).
#pragma once

#include <algorithm>
#include <cmath>

namespace swing {

enum Scene { kBandOnly, kTrainRide, kStation, kTelephone, kMorning, kOffice, kOldCar, kRainyDay, kLaundry, kCrossing,
             kBirdsong, kFireplace, kFarm, kWolves, kFootsteps, kSkating, kDanceFloor,
             kAnnouncement, kBigEngine, kChaos, kOwnTempos, kClock, kChurchBells,
             kHarbour, kCafe, kSummerNight, kOldRecord, kScenes };
enum Dance { kSwingDance, kTango, kSamba, kRumba, kPasoDoble, kChaCha, kDances };  // (dances.h)

struct Character { double energy = 0.34, humour = 0.5; Scene scene = kTrainRide; Dance dance = kSwingDance; };

// The band's manner. At energy 0.34 and humour 0.5 it is what the page had before there was a choice, a slow foxtrot at 92.
struct Manner { double tempo, swing, late, loose, vibrato, swell, phrasing, bounce, move, connect; };

inline Manner mannerOf(double energy, double humour, Dance dance = kSwingDance) {
  const double e = energy - 0.34, h = humour - 0.5;
  Manner m;
  m.tempo = std::round(92 * std::exp2(1.66 * e));        // 62 .. 197
  m.swing = 0.64 - 0.12 * e;                             // the faster, the more even
  m.late = 0.012 - 0.0265 * e;                           // s: a ballad lies back, a fast one leans forward
  m.loose = 0.35 + 0.2 * h;
  m.vibrato = std::max(0.2, (1 - 1.03 * e) * (1 - 0.3 * h));
  m.swell = 0.5 - 0.5 * e;
  m.phrasing = 1 + 0.4 * h;                              // a joke's heavy and light are further apart
  m.bounce = std::clamp(1 + 0.7 * e + 0.8 * h, 0.0, 1.5);
  m.move = 1 + 0.8 * h;
  m.connect = std::clamp(1 - 0.5 * std::max(0.0, e) - 0.5 * std::max(0.0, h), 0.0, 1.0);
  if (dance != kSwingDance) {
    // Straight eighths, on the beat, at the dance's own speed, which energy moves only a little; short notes in a tango and a paso doble, long in a rumba.
    static constexpr double kTempo[kDances] = {0, 126, 100, 102, 120, 120}, kShort[kDances] = {1, 1.35, 1.2, 0.7, 1.25, 1.2}, kJoined[kDances] = {1, 0.6, 0.6, 1, 0.6, 0.6};
    m.tempo = std::round(kTempo[dance] * std::exp2(0.5 * e)), m.swing = 0.5, m.late = 0.004 * (dance == kRumba);
    m.bounce = std::clamp(kShort[dance] + 0.5 * h, 0.0, 1.5), m.connect = kJoined[dance];
  }
  return m;
}
inline Manner mannerOf(const Character& c) { return mannerOf(c.energy, c.humour, c.dance); }

inline bool isBallad(const Character& c) { return c.energy < 0.2 && c.dance == kSwingDance; }   // (free time in the intro, the bass in two)
inline bool isSerious(double humour) { return humour < 0.3; }  // (the band only hints at the place, from far)
inline bool isJoking(double humour) { return humour >= 0.65; } // (someone comes in late, the real thing answers in the break)

}  // namespace swing
