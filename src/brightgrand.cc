#include "brightgrand.h"

#include <algorithm>
#include <cmath>

#include "knob.h"
#include "brightboard_data.h"
#include "vmath.h"

namespace pajupilli {

namespace {
double lerp(double a, double b, double t) { return a + (b - a) * std::clamp(t, 0.0, 1.0); }
double lerpLog(double a, double b, double t) { return std::exp(lerp(std::log(a), std::log(b), t)); }
}  // namespace

PianoDesign brightGrandDesign() {
  PianoDesign d = grandDesign();
  d.name = "bright-piano";
  d.seed = 7007;
  static const double kE = 2.02e11, kRho = 7850;
  // (research/bright_grand.md 3, 5, 7: the scale, the felt.)
  static const double kA0 = knobFrom("PJ_BRIGHTGRAND_A0", 1.66, 0, true, "a length, m"), kE2 = knobFrom("PJ_BRIGHTGRAND_E2", 1.16, 0, true, "a length, m");
  static const double kF2 = knobFrom("PJ_BRIGHTGRAND_F2", 0.76, 0, true, "a length, x the grand's");       // the lowest plain string, x the grand's length
  static const double kGauge = knobFrom("PJ_BRIGHTGRAND_GAUGE", 0.96, 0, true, "a diameter, x the grand's");  // its wire, x the grand's diameter (to 1 at C5)
  // (The felt 2 / 2.5 x the grand's and its loose outer layer half as thick made every blow bright,
  // the soft ones too: one colour at any touch, a toy's. A soft note is to be soft here as well,
  // the brightness a shade over the grand's that comes with the blow: research/bright_grand.md 11.)
  static const double kHard = knobFrom("PJ_BRIGHTGRAND_HARD", 1.3, 0, true, "a stiffness, x the grand's");    // the felt's stiffness at C4, x the grand's
  static const double kHardTop = knobFrom("PJ_BRIGHTGRAND_HARDTOP", 1.5, 0, true, "a stiffness, x the grand's");  // ... from C6 up
  // (the felt's loose outer layer a little thinner than the grand's: pressed denser; it is what
  // keeps a middling blow dark, research/piano.md 11: the brightness's main lever here)
  static const double kNap = knob("PJ_BRIGHTGRAND_NAP", 0.85);     // the nap, x the grand's thickness
  static const double kNapK = knob("PJ_BRIGHTGRAND_NAPK", 1.0);    // ... and its stiffness, x the grand's
  static const double kColour = knob("PJ_BRIGHTGRAND_COLOUR", 0.0);  // the felt's hardening under a hard blow, + the grand's
  static const double kMass = knobFrom("PJ_BRIGHTGRAND_MASS", 1.0, 0, true, "a mass, x the grand's");     // the hammers' mass, x the grand's
  // (The Yamaha C7's scale, the owner 2026-12-18: "bright piano should copy from Yamaha C7 design, particularly the bridge
  // design". Its bass bridge carries A0 .. G2, 23 copper-wound keys (the break G2 / G#2 since the scale of ~1990, a
  // technician's account), where the Steinway D's carries 20 (A0 .. E2): F2, F#2 and G2 wound too, on the bass bridge's
  // treble end, the wound law carried on (G2 1.10 m); the long bridge from G#2, its lowest plain string
  // PJ_BRIGHT_C7_GS2 (1.40 m), growing to the grand's lengths by C5. PJ_BRIGHT_C7 0: as before, the break at E2 / F2.)
  static const int kWound = knob("PJ_BRIGHT_C7", 1) != 0 ? 23 : 20;
  const PianoKey g20 = d.key[19];  // (the grand's top wound string: the core and tension the added wound keys take)
  const double gLenPlain = d.key[kWound].len;
  const double kPlain0 = kWound == 23 ? knobFrom("PJ_BRIGHT_C7_GS2", 1.40, 0, true, "a length, m") / gLenPlain : kF2;
  for (int key = 1; key <= 88; ++key) {
    PianoKey& s = d.key[key - 1];
    const double f = 440 * std::exp2((key - 49) / 12.0);
    if (key <= kWound) {  // copper-wound: the grand's core and tension on a shorter string: B ~ 1 / (T L^2)
      const double len = kA0 * fastPow(kE2 / kA0, (key - 1) / 19.0);
      if (key > 20) {  // (wound here, plain on the grand: its top wound string's core, tension and losses)
        s.tension = g20.tension;
        s.B = g20.B * (g20.len / len) * (g20.len / len);
        s.loss = g20.loss;
        s.b2 = g20.b2;
      } else {
        s.B *= (s.len / len) * (s.len / len);
      }
      s.len = len;
      s.mu = s.tension / ((2 * s.len * f) * (2 * s.len * f));
    } else if (key < 52) {  // plain: the grand's wire (a little thinner low down), shorter: B ~ d^2 / L^4
      const double t = (key - kWound - 1) / double(51 - kWound);
      const double dia = lerp(1.2e-3, 0.775e-3, (key - 21) / 67.0) * lerp(kGauge, 1.0, t);
      s.len *= kPlain0 * fastPow(1 / kPlain0, t);
      s.mu = kRho * M_PI * dia * dia / 4;
      s.tension = s.mu * (2 * s.len * f) * (2 * s.len * f);
      s.B = M_PI * M_PI * M_PI * kE * dia * dia * dia * dia / (256 * s.mu * f * f * s.len * s.len * s.len * s.len);
    }  // from C5 up: the grand's strings
    // The hammers: its maker's high-compression felt, firmer than the grand's from the tenor up.
    const double hard = key <= 40 ? lerpLog(1.0, kHard, (key - 1) / 39.0) : lerpLog(kHard, kHardTop, (key - 40) / 24.0);
    s.K *= hard;
    s.nap *= kNap;
    s.napK *= kNapK;
    s.colour += kColour * std::clamp((key - 20) / 20.0, 0.0, 1.0);
    s.mh *= kMass;
  }
  // (the wound strings' softer hammers (grandDesign's on keys 1-20, back by 25) carried to the C7's own wound keys:
  // 1-23, back by 28, as the upright's are to its break)
  if (kWound != 20) {
    const double kK = knob("PJ_PIANO_KWOUND", 0.6), kC = knob("PJ_PIANO_COLOURWOUND", 2.0), kP = knob("PJ_PIANO_PIVOTWOUND", 12.0);
    for (int key = 21; key <= kWound + 5; ++key) {
      PianoKey& s = d.key[key - 1];
      const double wg = std::clamp((25 - key) / 5.0, 0.0, 1.0), wu = std::clamp((kWound + 5 - key) / 5.0, 0.0, 1.0);
      if (wu <= wg) continue;
      s.K *= fastPow(kK, wu - wg);
      s.colour *= (1 + (kC - 1) * wu) / (1 + (kC - 1) * wg);
      s.pivot *= fastPow(kP, wu - wg);
    }
  }
  tuneByPartials(&d);
  // The keys evened to the concert grand's balance over the keyboard, as a voicer evens a scale
  // (dB at every sixth key from A0; by itself the shorter tenor strings speak ~3 dB under the
  // grand's against middle C and the hard treble hammers 3-5 dB over: measured as played in the
  // room, A-weighted, velocities 48, 80 and 112, smoothed over nine keys).
  static const double kEven = knob("PJ_BRIGHTGRAND_EVEN", 1);
  static constexpr double kEvenDb[16] = {-4.5, -2.2, 0.1, 2.1, 3.3, 4.5, 3.4, 0.8, -1.7, -1.5, -5.0, -4.9, -2.9, -1.3, -1.5, -2.2};  // (measured again with the softer felt, 2026-11-25)
  for (int key = 0; key < 88; ++key) {
    const int i = std::min(key / 6, 14);
    const double t = std::min((key - 6 * i) / 6.0, 1.0);
    d.key[key].levelDb = kEven * (kEvenDb[i] + t * (kEvenDb[i + 1] - kEvenDb[i]));
  }
  d.board.n = brightboard::kModes;
  d.board.patches = brightboard::kPatches;
  d.board.freq = brightboard::kFreq;
  d.board.loss = brightboard::kLoss;
  d.board.phi = brightboard::kPhi;
  d.board.patchVol = brightboard::kPatchVol;
  d.board.patchPos = brightboard::kPatchPos;
  pianoBoardFile("PJ_BRIGHT_BOARDFILE", &d);  // (a board to try: tools/brightboard.py -binary FILE)
  // (the board's own loss x 0.7: the long-sustaining aged spruce, the hard rim; a dealer's claim, a
  // small step: middle C's fall to -40 dB 9.5 s, the grand's 5.7)
  d.boardLoss *= knob("PJ_BRIGHTGRAND_ETA", 0.7);
  // The microphones: the grand's crossed pair, nearer: 30 cm over the strings, 40 cm from the belly
  // rail (over the hammers' half of the board), as a pop or studio grand is miked. (Placed, with
  // the board's outline, for evenness from key to key: in the top 22 keys 2.5 dB rms off the
  // neighbours' mean, the grand's 2.3; at 35 cm over the strings 3-5 dB.)
  const double mx = knob("PJ_BRIGHTGRAND_MICX", 0.40), mz = knob("PJ_BRIGHTGRAND_MICZ", 0.30);
  for (int c = 0; c < 2; ++c) {
    d.mic[c].x = mx;
    d.mic[c].z = mz;
  }
  return d;
}

}  // namespace pajupilli
