// The zahfa (madd): the slides of the maqam's melody (Director.md, "The slides"; the owner's notes,
// 2026-11-29). Planned before the song for each part that plays a line on an instrument whose pitch
// can slide, when the piece is in a maqam (src/maqam.h):
//   - within the jins: between neighbouring degrees, a semitone, a neutral or a whole tone, hijaz's
//     augmented second; now and then the fourth scooped up from the tonic. Never chromatic;
//   - the melody's gravity: down much more than up, most of all down into the tonic at a phrase's
//     end (slow, weeping); up into the ghammaz (the fifth, the fourth), across hijaz's wide step,
//     and over the neutral degrees more than elsewhere;
//   - asymmetric: up, the pitch lingers by the lower note and runs into the upper one at the very end
//     (delayed arrival); down, it lets go early and sinks;
//   - the ta'wir: a long note bent by a fraction of a quarter tone (20-45 c) and let back;
//   - the hazzah: the vibrato on the note a slide settles on, wider, slower, sooner.
// Not in fast passages, not two in a row but at a cadence, at most about one a second.
#pragma once

#include <string>
#include <vector>

namespace pajupilli {

// How an instrument slides: by the pitch wheel's roll, `up` / `down` cents at its full turn (0: not
// that way), the last part of the note before bent to the next; or the fingers and the lips (a wind:
// the half-holed glide into the next note).
struct SlideMeans {
  double up = 0, down = 0;
  bool wind = false;
  bool any() const { return up > 0 || down > 0 || wind; }
};
SlideMeans slideMeans(const char* instrument, bool wind, bool circuit);

struct SlideNote {  // a part's line, in time order
  double on, off;
  int key;
  SlideMeans means;
};
struct Slide {
  enum Kind { kZahfa, kTawir } kind = kZahfa;
  int note = 0;          // into the line: zahfa, from this note into the next
  double t0 = 0, t1 = 0; // when
  double cents = 0;      // how far (zahfa: at t1; ta'wir: in the middle)
  bool cadence = false;
  // Its place at time t, as a share of `cents`.
  double at(double t) const;
};
std::vector<Slide> planSlides(const std::vector<SlideNote>& line, int tonic, unsigned seed);

}  // namespace pajupilli
