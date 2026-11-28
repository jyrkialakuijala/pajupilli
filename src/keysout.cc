#include "keysout.h"

#include "fmsynth.h"
#include "tinepiano.h"

namespace pajupilli {

bool isKeysOutput(const std::string& word) { return tinePianoOutNamed(word) >= 0; }

bool setKeysOutput(const Instrument& in, const std::string& word) {
  const int out = tinePianoOutNamed(word);
  if (out < 0) return false;
  if (tinepiano(in)) {
    tinePianoOut() = out;
    return true;
  }
  if (fmPiano(in) && out >= 2) {
    fmPianoOut() = out;
    return true;
  }
  return false;
}

const char* keysOutputHelp() {
  return "electric-piano-1 takes :preamp, :suitcase, :di, :combo, :leslie; electric-piano-2 :di, :combo, :leslie";
}

}  // namespace pajupilli
