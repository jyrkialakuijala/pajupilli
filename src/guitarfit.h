// A part written for another instrument (-reinstrument), laid out on a guitar before it is played (research/jazz_guitar.md 13.8).
// Six strings and one left hand are all there is. The whole part is read: which note on which string, at which fret or as which
// harmonic, what is left out, what is let go early, so that the strings the notes to come need are free when they come (the top
// string is not taken by a note another string can have, if a higher one follows; high notes together go to other strings as
// harmonics). A beam search over the onsets: each way of playing so far carried on with the notes that follow.
//   - Left out first: a pitch class sounding already, a fifth, inner notes, soft ones; the top note last, then the bottom one.
//   - A note still held is cut only at a cost: what is left of it, by how much it is heard.
//   - The left hand: what is stopped together within four frets (five above the 7th); four fingers (a barre at the lowest).
//   - Keys under E2: octave and twelfth on two strings; or an octave up. Over the top fret: harmonics; or an octave down.
#pragma once

#include <string>
#include <vector>

#include "guitarinst.h"

namespace pajupilli {

struct FitNote { double t, off; int key, vel; int string = -1; };  // (string: it must be that one)
// A pianist's glissando down the white keys: on a guitar one finger pressed on, gliding down every fret, from the same first key to
// the same last one in the same time; on another string (picked again) where one is not long enough. Keys past the fingerboard
// stay notes of their own, the glide from the top fret or to the first.
struct FitGliss {
  struct Part { int string, from, to; double t, off; int vel; };  // (keys)
  std::vector<int> notes;   // the keys it replaces, the first and the last among them
  std::vector<Part> parts;
  bool first, last;         // (the first and the last key are on the fingerboard: the glide's own ends)
};
std::vector<FitGliss> findGlissandi(const std::vector<FitNote>& notes, const GuitarSpec& spec);

// notes by onset; one place each, in their order.
std::vector<FitPlace> fitGuitar(const std::vector<FitNote>& notes, const GuitarSpec& spec, std::string* say);

}  // namespace pajupilli
