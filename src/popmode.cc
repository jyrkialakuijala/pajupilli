#include "learningbare.h"
#include "popmode.h"

#include <algorithm>
#include <cstdio>

#include "knob.h"

namespace pajupilli {

bool& popPiece() {
  static bool pop = false;
  return bareOr(pop);
}

PopVerdict popVerdict(const PopInput& in) {
  PopVerdict r;
  static const int mode = int(knob("PJ_POP_MODE", 1)), need = int(knob("PJ_POP_SCORE", 3));
  long mel = 0, strokes = 0;
  for (int n : in.notes) mel += n;
  for (int n : in.drums) strokes += n;
  auto share = [&](int a, int b) {  // programs a .. b of the melodic notes
    long s = 0;
    for (int p = a; p <= b; ++p) s += in.notes[p];
    return mel > 0 ? double(s) / mel : 0.0;
  };
  auto stroke = [&](std::initializer_list<int> keys) {  // those keys of the drum strokes
    long s = 0;
    for (int k : keys) s += in.drums[k];
    return strokes > 0 ? double(s) / strokes : 0.0;
  };
  // A drum part with the makings of a steady beat: a bass drum, and a snare or claps, enough of each.
  const long kick = in.drums[35] + in.drums[36], back = in.drums[38] + in.drums[40] + in.drums[39];
  r.beat = strokes >= 100 && kick >= 24 && back >= 24;
  auto add = [&](int points, bool is, const char* what) {
    if (!is) return;
    r.score += points;
    char b[64];
    std::snprintf(b, sizeof b, "%s%s %+d", r.why.empty() ? "" : ", ", what, points);
    r.why += b;
  };
  const double pad = share(88, 95), lead = share(80, 87), synBass = share(38, 39), dist = share(29, 30);
  const double upright = share(32, 32), elBass = share(33, 37);
  add(2, pad + lead + synBass >= 0.05, "synths");
  add(1, pad >= 0.02, "pads");
  add(1, synBass > 0.005, "a synth bass");
  add(1, share(48, 51) >= 0.02, "a string ensemble");
  add(1, share(4, 5) >= 0.02, "an electric piano");
  add(1, share(52, 54) >= 0.02, "choir or voice pads");
  const int aux = (stroke({39}) >= 0.01) + (stroke({54}) >= 0.01) + (stroke({82, 69, 70}) >= 0.01);
  add(std::min(aux, 2), aux > 0, "claps, tambourine or shaker");
  add(1, in.fourFloor >= 0.5, "four on the floor");
  add(1, in.sixteenths >= 0.25, "sixteenths on the hi-hat");
  add(1, in.beats > 0 && strokes / in.beats >= 4, "busy drums");
  add(1, in.kit == 24 || in.kit == 25, "an electronic kit");
  add(1, in.parts >= 8, "eight or more parts");
  add(-3, dist >= 0.10, "distorted guitars");
  add(-1, dist >= 0.03 && dist < 0.10, "some distorted guitar");
  add(-3, upright >= 0.02 && elBass + synBass < upright, "an upright bass carries the line");
  add(-2, in.swung >= 0.4, "swung");
  add(-4, (in.kit >= 32 && in.kit <= 47), "a jazz or brush kit");
  const long hat = in.drums[42] + in.drums[44] + in.drums[46], ride = in.drums[51] + in.drums[53] + in.drums[59];
  add(-2, hat + ride > 0 && hat < ride, "the ride leads");
  add(-1, share(56, 71) >= 0.25, "horns carry it");
  r.pop = mode == 2 ? strokes > 0 : mode == 1 && r.beat && r.score >= need;
  return r;
}

}  // namespace pajupilli
