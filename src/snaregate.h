// The snare and the toms gated (research/gated_snare.md), chosen per piece (planDrumGates, -play; printed on
// stderr). Each drum here is a model of its own, so nothing leaks into it and there is no bleed to
// cut: what a gate changes is the drum's own tail.
//   - The snare: its direct sound is left alone (dry, it is 20 dB down after 0.1 s by itself). Its
//     room's late field is a gated reverb: up while the gate is open, down by the range after.
//   - The toms, by default (PJ_TOM_CLOSE): close-miked, their own sound left alone, the room's late field turned down and shut
//     after the stroke. With PJ_TOM_GATE instead their close sound (the direct sound and the walls' first reflections) is
//     gated and the room's late field carries the natural decay, untouched.
// A gate opens on a stroke within `thresh` dB of the drum's recent loudest, on the dry sound in
// the key's band (which reaches the microphones some ms later: the lookahead); stays open until the
// key is `drop` dB under the stroke's own peak, or 4 dB under the opening threshold; then the hold; then
// the release, exponential.
//   PJ_SNARE_GATE (1), PJ_TOM_GATE (0): 0 never, 1 by the rule, 2 always (with sticks, in a room).
//   PJ_SNARE_GATE_RANGE (40) dB, _HOLD (0.12) s, _RELEASE (0.18; at most an eighth note less the
//   hold, at least 0.08) s, _THRESH (20) dB, _LO (140), _HI (600) Hz, _BODY (6): the late field this
//   many dB up while open (the gated reverb proper; a plain expander: _BODY 0, _RANGE 8, _HOLD 0.06).
//   PJ_SNARE_GATE_OTHER (0): the plain expander (8 dB, 60 ms, nothing turned up) where the rule holds but the
//   band is another era's (few synths): 1; everywhere the rule holds, in place of the gated reverb: 2.
//   PJ_TOM_CLOSE (1): where the toms' rule holds (an amplified band's loud fills) the toms of a rock
//   record: close microphones, the desk's presence (src/tom.cc) and the room's late field -9 dB (PJ_TOM_CLOSE_ROOM),
//   shut a further PJ_TOM_CLOSE_RANGE (14) dB after the stroke. 0: never, 2: always with sticks. (Without PJ_TOM_GATE.)
//   PJ_TOM_GATE_RANGE (25) dB, _HOLD (1), _RELEASE (1): x each drum's own, _DROP (10) dB, _THRESH (20) dB.
#pragma once

#include <string>
#include <vector>

namespace pajupilli {

// The piece as the rules need it.
struct DrumStroke { double beat; int key, velocity; };  // (in quarter notes; GM key)
struct DrumGateInput {
  std::vector<DrumStroke> snare, toms;  // the drum channel's 38 and 40; its 41 .. 50 toms; in time order
  int crossSticks = 0, rolls = 0;       // ... 37; the held rolls (XG 29, GS 25)
  bool brushes = false;                 // a kit not played with sticks (brushes, a jazz kit, an orchestra's)
  bool jazz = false, classical = false, ballad = false, electricBass = false, amped = false;
  bool power = false;                   // the file chose the Power kit (GS, program 17): the 1980s' big kit, whatever the band
  double bpm = 120, barBeats = 4;       // (bpm: the tempo map's, the median over the snare's strokes)
  int notes[128] = {};                  // the melodic channels' note-ons by GM program (0 ..)
};
struct DrumGate {
  bool on = false, close = false;       // close: the close sound, not the late field
  double range = 40, body = 6, hold = 0.12, release = 0.18, thresh = 20, drop = 60, lo = 140, hi = 600;
  double decay = 0.010;                 // the key's level detector's fall (s)
};
// PJ_SNARE_GATE's and PJ_TOM_GATE's verdicts for the piece, kept for drumGate(); to print.
std::string planDrumGates(const DrumGateInput& in);
// The toms close-miked for the piece (PJ_TOM_CLOSE; before a file is read: no).
bool tomsClose();
// The piece's gate on an instrument (nullptr: none; before a file is read: none).
const DrumGate* drumGate(const char* inst);

}  // namespace pajupilli
