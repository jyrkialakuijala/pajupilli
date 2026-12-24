// The singer's words as lines to read: -play prints each a few seconds before it is sung (the owner, 2026-12-23:
// "Singing: fremd bin ich eingezogen, ..."). Text only: nothing here is heard.
#pragma once

#include <string>
#include <vector>

#include "jazzsinger.h"

namespace pajupilli {

struct SungLine {
  double on = 0, off = 0;  // s from the start of the rendering: its first syllable's start, its last note's end
  std::string text;        // UTF-8, no control characters
  std::string voices;      // who sings it, where not every part does ("": all)
};

// One part's notes, as its singer has them (JazzSinger::sung), in lines: the syllables joined to words, a line ended
// between two words at a rest, at a punctuation mark once it has some length, or when it is long.
std::vector<SungLine> sungLines(const std::vector<SungNote>& notes);

// Several parts' lines (each with its voice's name) in the order they begin; the same words begun together are one line.
std::vector<SungLine> joinSungLines(const std::vector<std::pair<std::string, std::vector<SungLine>>>& parts);

}  // namespace pajupilli
