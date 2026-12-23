// The hammered dulcimer (General MIDI 16), on the piano's strings and
// hammers (piano.h; research/chromatic_percussion.md 7): courses of two or
// three steel strings over a trapezoidal box, struck near the bridge with
// light wooden hammers faced with leather, and no dampers: every note rings on
// into the next. A large chromatic concert dulcimer (the body of a Dusty
// Strings D650/D670: rails 50" and 18", 23" deep), its compass G2 .. A6
// (src/bassinst.cc; the player folds other notes in by octaves, and only these
// 51 courses are computed: src/pianoinst.cc).
//
// Its own box (tools/dulcimerboard.py, src/dulcimerboard_data.h): a 6 mm
// spruce top 1.07 m by 0.38 m by 0.49 m deep; the treble bridge 2/5 across
// (25 courses, a fifth apart on its two sides: D4 .. F5 sound on its right,
// F#5 .. A6 on its left) and the bass bridge 9 cm in from the right (G2 ..
// C#4), each on a brace joining the top to a 6 mm birch-ply back; the air in
// the three chambers between the braces, two of them with a rose (a Helmholtz
// resonance with the top: 79 and 95 Hz). Its lowest structural resonances 137,
// 182, 221 Hz (a 16/15 measured: 189, 220 Hz; Christensen et al. 2012).
// PJ_DULCIMER_GRANDBOARD=1: the grand's board and microphones, as before.
//
// Measured with this box (-note, to -30 dB from the peak, the median of each
// octave and its spread): G2-F#3 3.8 s (2.2-5.0), G3-F#4 2.6 s (1.4-5.2),
// G4-F#5 2.2 s (0.6-4.2), G5-A6 1.2 s (0.3-2.3).
#include <algorithm>
#include <cmath>

#include "knob.h"
#include "detune.h"
#include "dulcimerboard_data.h"
#include "piano.h"
#include "vmath.h"

namespace pajupilli {

PianoDesign dulcimerDesign() {
  PianoDesign des = grandDesign();
  des.name = "dulcimer";
  static const double kE = 2.02e11, kRho = 7850;
  const double hard = knob("PJ_DULCIMER_HARD", 6.0), near = knob("PJ_DULCIMER_STRIKE", 0.14);
  // x the grand's string losses, at the bottom and at the top key.
  const double ring = knob("PJ_DULCIMER_LOSS", 4.8), ring2 = knob("PJ_DULCIMER_LOSS2", 2.2);
  const double ringTop = knob("PJ_DULCIMER_LOSSTOP", 1.6), ring2Top = knob("PJ_DULCIMER_LOSS2TOP", 1.0);
  for (int key = 1; key <= 88; ++key) {
    PianoKey& s = des.key[key - 1];
    const int midi = key + 20;
    const double f = 440 * std::exp2((key - 49) / 12.0);
    s.strings = midi < 55 ? 2 : 3;
    // The scale: 166 mm at D6, 1.7 times longer for each octave down (not
    // twice: the wire thickens instead), no longer than 1.2 m.
    s.len = std::clamp(0.166 * fastPow(1.7, (86 - midi) / 12.0), 0.10, 1.2);
    const double d = midi >= 62 ? 0.5e-3 : std::min(0.9e-3, 0.5e-3 + 0.4e-3 * (62 - midi) / 19.0);
    s.mu = kRho * M_PI * d * d / 4;
    s.tension = s.mu * (2 * s.len * f) * (2 * s.len * f);
    if (s.tension < 80) {  // (the lowest courses are overspun: mass without stiffness)
      s.tension = 80;
      s.mu = s.tension / ((2 * s.len * f) * (2 * s.len * f));
    }
    s.B = M_PI * M_PI * M_PI * kE * d * d * d * d / (64 * s.tension * s.len * s.len);
    s.strike = near;
    // The hammers: a few grams of wood, their striking face leather: far
    // harder than a piano's felt, and no soft outer layer.
    s.mh = 1e-3 * (3.5 - 1.5 * (key - 1) / 87.0);
    s.K *= hard;  // (and the losses below: shares of the grand's own, grandDesign(). What changes those there changes these:
                  // the dulcimer is heard again then. PJ_PIANO_DUMPKEYS=2 prints what they come to.)
    s.p = 2.2;
    s.colour = 0;
    s.nap = 0;
    s.napK = 0;
    s.hasDamper = false;
    // The strings lose their sound far sooner than a grand's: short, thin
    // wire on small bridges over a light board. (Set by ear in two steps, on
    // the grand's board; the decays they give now are in the header.)
    s.loss *= ring * (1 + (ringTop / ring - 1) * (key - 1) / 87.0);
    s.b2 *= ring2 + (ring2Top - ring2) * (key - 1) / 87.0;
  }
  tuneByPartials(&des);
  // The courses are never quite in tune with themselves: the shimmer.
  const double mistune = knob("PJ_DULCIMER_MISTUNE", 1.0) * detuneAll();
  des.unisonCents[0] = mistune * 1.2;
  des.unisonCents[1] = mistune * 0.8;
  des.pedalNoise = 0;  // (no dampers)
  if (knob("PJ_DULCIMER_GRANDBOARD", 0)) return des;  // (for comparison: the grand's board and microphones)
  des.board.n = dulcimerboard::kModes;
  des.board.patches = dulcimerboard::kPatches;
  des.board.freq = dulcimerboard::kFreq;
  des.board.loss = dulcimerboard::kLoss;
  des.board.phi = dulcimerboard::kPhi;
  des.board.patchVol = dulcimerboard::kPatchVol;
  des.board.patchPos = dulcimerboard::kPatchPos;
  // Over the instrument as it lies on its stand (x from the player's rail back, y from the left
  // pin block, z over the top): the grand's crossed pair (its pattern and angle) 70 cm over the
  // middle of the top, between the two bridges, the left microphone the treble's.
  const double mx = knob("PJ_DULCIMER_MICX", 0.25), my = knob("PJ_DULCIMER_MICY", 0.55), mz = knob("PJ_DULCIMER_MICZ", 0.70);
  for (int c = 0; c < 2; ++c) {
    const double sgn = c ? 1 : -1;
    des.mic[c] = {mx, my + sgn * 0.085, mz, sgn * std::fabs(des.mic[c].angleDeg), knob("PJ_DULCIMER_MICPAT", des.mic[c].pattern)};
  }
  return des;
}

}  // namespace pajupilli
