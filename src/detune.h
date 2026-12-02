// Detuning: two or more sounders of one note tuned a little apart, so that they beat or shimmer
// (Detuning.md): a key's strings, an accordion's reed sets, an FM piano's generators, two arcs.
// What every such place needs, said once:
//   - the unit its builder counts in (Apart), which decides how the beat changes over the keyboard;
//   - where each sounder stands round the note (eitherSide);
//   - one scale for all of them (detuneAll, PJ_DETUNE), beside each instrument's own knob.
// How wide, each sounder's own share of it and when it is drawn (once for the instrument, for a
// seat, at every key press) stay with the instrument: those are its character.
#pragma once

#include <cmath>

#include "knob.h"

namespace pajupilli {

// The unit a detuning is counted in.
//   kCents: f x 2^(c / 1200). The beat doubles each octave up: strings tuned by interval, synths.
//   kHertz: f + b. The same beat everywhere, wider in cents in the bass: a neglected piano, pipes.
//   kBeats: f + b x sqrt(f / 440), beats a second at A4 rising slowly with pitch: a reed tuner's count.
//   kShare: f x (1 + s): a string's two directions, a resonator beside its bar.
enum class Apart { kCents, kHertz, kBeats, kShare };

// A sounder `amount` (in `unit`) off a note at f Hz: how many hertz, cents, and its frequency's ratio.
inline double apartHz(Apart unit, double amount, double f) {
  switch (unit) {
    case Apart::kCents: return f * (std::exp2(amount / 1200) - 1);
    case Apart::kHertz: return amount;
    case Apart::kBeats: return amount * std::sqrt(f / 440);
    case Apart::kShare: return f * amount;
  }
  return 0;
}
inline double apartCents(Apart unit, double amount, double f) {
  switch (unit) {
    case Apart::kCents: return amount;
    case Apart::kHertz: return 1200 * std::log2(1 + amount / f);
    case Apart::kBeats: {
      const double b = amount * std::sqrt(f / 440);
      return 1200 * std::log2(1 + b / f);
    }
    case Apart::kShare: return 1200 * std::log2(1 + amount);
  }
  return 0;
}
inline double centsRatio(double cents) { return std::exp2(cents / 1200); }
inline double apartRatio(Apart unit, double amount, double f) {
  return unit == Apart::kCents ? centsRatio(amount) : unit == Apart::kShare ? 1 + amount : 1 + apartHz(unit, amount, f) / f;
}

// A unison's layout: where sounder j of n stands, in spreads from the note. Two: half a spread
// flat, half sharp. Three: one flat, one true, one sharp. One: on the note.
inline double eitherSide(int j, int n) { return j - (n - 1) / 2.0; }

// x every unison's spread (PJ_DETUNE, 1; 0: every unison exactly in tune; 2: twice as wide), for
// hearing what the detuning does. Each instrument's own knob multiplies with it.
inline double detuneAll() {
  static const double k = knob("PJ_DETUNE", 1.0);
  return k;
}

}  // namespace pajupilli
