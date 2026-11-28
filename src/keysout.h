// An electric piano's output asked for on the command line: -inst electric-piano-1:leslie,
// -reinstrument grand-piano=electric-piano-2:combo. The tine piano (src/tinepiano.h) has preamp,
// suitcase, di, combo and leslie; the FM piano (src/fmsynth.h) di, combo and leslie.
#pragma once

#include <string>

#include "instrument.h"

namespace pajupilli {

bool isKeysOutput(const std::string& word);  // (an output's name)
// The instrument's output set to word's (false: it has no such output).
bool setKeysOutput(const Instrument& in, const std::string& word);
const char* keysOutputHelp();  // (which instrument takes which, for the error messages)

}  // namespace pajupilli
