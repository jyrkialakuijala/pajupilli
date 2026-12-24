// What -out_mp4's wind tile (src/windtile.h) is told of an instrument and its player: plain data, read from the
// model and the player between the blocks of a rendering, never written back.
#pragma once

#include <string>
#include <vector>

namespace pajupilli {

// The instrument as its model is built (Tube::windShape), lengths in m from the top (the reed's tip, the lips).
struct WindShape {
  struct Hole { float x, b, padR; bool finger, normallyClosed; };  // place, radius, its pad's (or finger's) radius
  std::string name, family;
  bool transverse = false;
  float end = 0;            // the bore's length
  std::vector<float> bore;  // its diameter at even steps from 0 to end
  std::vector<Hole> holes;
  int valves = 0;           // a brass instrument's (0: none, a woodwind), its slide's tube at the most (m; 0: no slide)
  float slide = 0;
};

// A bassoon's fold (a Heckel's measures, m along the bore from the reed's tip): the bocal's end in the wing joint, the
// turn at the boot's bottom, the two bores' distance; the bell's end is kBell over the turn.
struct BassoonFold {
  static constexpr double kEnd = 2.6255, kCrook = 0.355, kTurn = 1.240, kGap = 0.046, kBell = kEnd - kTurn;
};

// The player and the keys at one moment.
struct WindFrame {
  static constexpr int kHoles = 32;
  double t = 0;           // s in the written sound
  double air = -1;        // the air drawn from the lungs since the start (m^3); < 0: the model does not tell
  float lung = 0;         // the breath's pressure, the vibrato in it (Pa)
  float vib = 0, vibDepth = 0;  // the vibrato: its pulse now (-vibDepth .. vibDepth) and its depth, shares of the pressure
  float tongue = 1;       // 0 the tongue on the reed .. 1 off it
  float down = 0, side = 0;  // the pose the room hears (radians: HeldAim::step, Performer::project)
  // (a bassoon's, HeldAim::stepSeated: its turn about the boot, side the bell to the listener's right, down it ahead)
  bool on = false, moves = false;  // blowing a note; the pose is the sound's (false: it sounds from a still point)
  float open[kHoles] = {};  // each hole's opening, 0 closed .. 1 open
  float valve[4] = {}, slide = 0, mute = 0;  // brass: each valve 0 up .. 1 down, the tube the slide adds (m), the mute 0 .. 1
};

}  // namespace pajupilli
