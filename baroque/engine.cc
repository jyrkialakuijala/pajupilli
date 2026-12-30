// Pajupilli's file player for the page: one call plays one file, some of its parts (or all), and hands the sound over as it is made. Every worker of
// the page has an engine of its own, plays one song once and is then thrown away: pajupilli keeps what it has read of a song for its whole life.
#include "engine.h"

#include <emscripten.h>

#include <algorithm>
#include <string>
#include <vector>

#include "../src/director.h"
#include "../src/instrument.h"
#include "../src/midifile.h"
#include "../src/room.h"
#include "../src/maqam.h"

using namespace pajupilli;

EM_JS(void, tellNote, (double t, int channel, int key, int velocity, double beat), { Module.onNote(t, channel, key, velocity, beat); });
EM_JS(void, tellReady, (double seconds), { Module.onReady(seconds); });
EM_JS(void, tellSound, (int channel, int number, const float* p, int frames), { Module.onSound(channel, number, HEAPF32.subarray(p >> 2, (p >> 2) + 2 * frames)); });

namespace {
constexpr int kChunk = 24000;  // (0.5 s: a message to the page for each part)
std::vector<float> gPart[16];  // (interleaved; empty: a channel that has never played)
int gAt = 0, gNumber = 0;  // (frames in the pieces now, and how many pieces went before)
void flush() {
  for (int c = 0; c < 16; ++c)
    if (gAt && !gPart[c].empty()) {
      tellSound(c, gNumber, gPart[c].data(), gAt);
      std::fill(gPart[c].begin(), gPart[c].end(), 0.0f);
    }
  gAt = 0;
  ++gNumber;
}
}  // namespace

void baroqueNote(double t, int channel, int key, int velocity, double beat) { tellNote(t, channel, key, velocity, beat); }
void baroqueReady(double seconds) { tellReady(seconds); }
void baroquePart(int channel, const float* left, const float* right, float gain, float gainStep, int frames) {
  // (a channel may have several parts, as a recorder player's instruments: added; a block never straddles a chunk, 24000 = 375 x 64)
  std::vector<float>& to = gPart[channel & 15];
  if (to.empty()) to.assign(2 * kChunk, 0.0f);
  for (int i = 0; i < frames && gAt + i < kChunk; ++i) {
    const float g = gain + gainStep * float(i + 1);
    to[2 * (gAt + i)] += g * left[i];
    to[2 * (gAt + i) + 1] += g * right[i];
  }
}
void baroqueBlock(int frames) {
  gAt += frames;
  if (gAt >= kChunk) flush();
}

extern "C" {
// only: the channels heard ("ch1,ch3"; "": all). instruments: -reinstrument's rules. Returns 0 when the song has been played to its end.
EMSCRIPTEN_KEEPALIVE int br_play(const char* path, const char* only, const char* instruments, const char* room, const char* style, double start, double pitch) {
  if (*instruments && !setReinstrument(instruments)) return 2;
  if (*only) setOnly(only);
  if (*style) setDirectorStyle(style);
  if (start > 0) setPlayStart(start);
  concertPitch() = pitch;
  const int r = playMidiFile(path, "/dev/null", findRoom(room), "", false, true);
  flush();
  return r;
}
}
