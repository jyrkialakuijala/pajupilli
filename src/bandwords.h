// The words a string band calls out on its stage (the owner, 2026-12-01: "one more time", "last time", "take it home", an instrument's
// name, "yeah!", "pick it!", "go on!"), spoken by puhuja's folds and tract (src/puhuja) as a shout: high in the speaker's voice, the
// breath pressed, the mouth wide, the stressed vowels long and falling. Said when planBandLife (src/bandlife.h) asks.
#pragma once

#include <cstdint>
#include <vector>

namespace pajupilli {

enum class CallWord {
  kYeah, kPickIt, kGoOn, kOneMore, kOneMoreTime, kTakeItAgain, kLastTime, kTakeItHome, kBringItHome,
  kBanjo, kFiddle, kGuitar, kMandolin, kBass, kCount
};
const char* callWordText(CallWord w);

struct SpokenCall {
  std::vector<float> x;  // 48 kHz, its loudest 50 ms at an rms of 0.1 x its strength's share
  double beatAt = 0;     // s into x: where its last stressed vowel begins (it is put on the beat)
};
// who: 0 the guitarist, 1 the bass player, 2 the banjo player (men), 3 the fiddler (a woman); strength 0 .. 1.
SpokenCall speakCall(CallWord w, int who, double strength, std::uint64_t seed);

}  // namespace pajupilli
