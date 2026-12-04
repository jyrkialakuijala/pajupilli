// The flutist learning the instrument: for each note, find the lip coverage
// (rolling in / out) that puts it in tune, and a breath pressure that makes it
// sound in the right register. Runs the full model, ~0.5 s at startup.
#pragma once

#include <cstdio>

#include "instrument.h"

namespace pajupilli {

struct Calibration {
  // Learned at mezzo-forte (dynamics 0.5), and the lip coverage again at the
  // note's softest playable dynamics (dynLo) and at forte (0.85): flutists cover
  // more when loud and less when soft to stay in tune.
  double cover[128];    // uncovered-width multiplier at dynamics 0.5
  double coverLo[128];  // ... at dynLo
  double coverHi[128];  // ... at kCalDynHi
  double dynLo[128];    // softest dynamics that holds the register (+ margin)
  double dynHi[128];    // loudest (the designed instruments; the flutes: 1)
  double press[128];    // lung pressure multiplier
  double jet[128];      // jet length (lip-to-edge) multiplier
  double jetSoft[128];  // a flute's jet under mezzo-forte: x (breath / mezzo-forte's)^(jetSoft / 2), the lips forward (0: kept)
  double damp[128];     // a reed: the lips' damping on it, multiplier (a note that will not hold its register otherwise)
  float cents[128];     // remaining error after calibration (mezzo-forte)
  int fingering[128];   // which fingering (0 standard, 1 the alternate: brass)
  bool ok[128];
  // The note as the player plays it with all of the above, held from the key (calibrate.cc,
  // holdNote, verifyNote): why it fails (kHeldOk: it holds), where its worst frame was (cents,
  // unfolded: an octave is 1200, not 0), when (s) and at which dynamics. A note that fails keeps
  // the settings that came nearest (the player still has them) but not ok[]: -cal says so.
  enum Held : unsigned char { kHeldOk, kHeldNone, kHeldSilent, kHeldRegister, kHeldOff, kHeldUnclear };
  unsigned char held[128];
  float heldCents[128], heldAt[128], heldDyn[128];
  // A reed's note as it starts, before the ear: its error (cents) at kOffs dynamics from dynLo to
  // dynHi, and what the ear's trim of the lips (log) then moves it (Performer::pitchTrim).
  static constexpr int kOffs = 5;
  float off[128][kOffs] = {};
  float earSlope[128][kOffs] = {};
  // A brass note's lips as the walk centred them in tune at dynamics 0, 0.1 .. 1 (multipliers; 0:
  // not reached). The lips follow these where they are known (Performer::coverAt): the line from
  // mezzo-forte to the loudest put them too high between (the trumpet's F#4 +10 c at 0.7).
  static constexpr int kCurve = 11;
  float curve[128][kCurve] = {};
  // A brass note's lips meeting when loud (a brass ff form, lipcontact.h brassFF): x the form's own (1),
  // or 0 where the walk reached further without it (Performer::contactTrim).
  float contact[128];
  // A brass note's inward lip mode falling when loud (the form's lip2Dyn): x 1 where the walk reached further with it, else 0
  // (1 without a form: PJ_LIP2_DYN set by hand as before).
  float lip2[128];
  Calibration() {
    for (int i = 0; i < 128; ++i) {
      cover[i] = coverLo[i] = coverHi[i] = press[i] = jet[i] = damp[i] = 1;
      contact[i] = lip2[i] = 1;
      jetSoft[i] = 0;
      dynLo[i] = 0;
      dynHi[i] = 1;
      cents[i] = 0;
      fingering[i] = 0;
      ok[i] = false;
      held[i] = kHeldNone;
      heldCents[i] = heldAt[i] = heldDyn[i] = 0;
    }
  }
};
constexpr double kCalDynHi = 0.85;

// Sounding MIDI notes lo..hi (default: the instrument's whole range).
Calibration calibrate(const Instrument& inst, double a4, FILE* log, int lo = -1, int hi = -1);
// A bagpipe's chanter: the note's offset from equal temperament (cents), just against the drones'
// A (src/calibrate.cc); 0 for any other instrument.
double chanterJustCents(const Instrument& inst, int m);

}  // namespace pajupilli
