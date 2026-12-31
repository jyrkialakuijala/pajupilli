// The worker that gets the band's shouted lines ready (crier.h), apart from the band's own engine: build/crier.wasm, loaded by the page when the band is first asked to shout.
#include <algorithm>

#include "crier.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define API extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define API extern "C"
#endif

namespace { std::vector<float> gCried; }
API int cry_say(int who, int saying, float beat, uint32_t a, uint32_t b) {  // (how many samples it is; engine.cc sw_ask has the saying, the beat and the two numbers)
  gCried = swing::cry(std::clamp(who, 0, swing::kCriers - 1), saying, beat, uint64_t(a) << 32 | b);
  return int(gCried.size());
}
API float* cry_out() { return gCried.data(); }
API int cry_criers() { return swing::kCriers; }
