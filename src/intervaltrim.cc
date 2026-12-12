#include "intervaltrim.h"

#include <cstdlib>
#include <cstring>

#include "instrument.h"
#include "intervaltrim_data.h"
#include "knob.h"

namespace pajupilli {

double intervalTrimDb(const Instrument& inst, int from, int to, bool slur) {
  static const bool kOn = knob("PJ_INTERVAL_TRIM", 1) > 0;
  if (!kOn || from < 0 || to < 0 || from == to) return 0;
  int iv = to - from;
  // (a leap past the octave: as the interval within it, in its direction; the octave itself as the octave)
  while (iv > 12) iv -= 12;
  while (iv < -12) iv += 12;
  for (const IntervalTrimRow& r : kIntervalTrims)
    if (r.name && r.slur == int(slur) && std::strcmp(r.name, inst.name) == 0) return r.db[iv + 12];
  return 0;
}

}  // namespace pajupilli
