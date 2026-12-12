// Every model idea is a knob: an environment variable with a default.
#pragma once

#include <cstdlib>

namespace pajupilli {

inline double knob(const char* name, double def) {
  const char* v = std::getenv(name);
  return v && *v ? std::atof(v) : def;
}

// PJ_BODY_OUT=1: an instrument with a body (the bowed family, the pianos, harpsichords and dulcimer, the harp, the
// acoustic guitars, the modal plucked instruments) sends out what its strings give the body, not what the body
// radiates. The body still steps and stays coupled to the strings: the performance is the same, only what
// leaves the instrument is chosen. nuotintaja/kaikukoppa's truth, 2026-12-12.
inline bool bodyOut() {
  static const bool k = knob("PJ_BODY_OUT", 0) > 0;
  return k;
}
// PJ_VIB_OUT (1): x every bowed string's and wind's own vibrato where it reaches the sound (the hand's cents, the
// breath's pressure); its wheels still turn, so 0 plays the same performance without it: nuotintaja/mankeli's truth,
// 2026-12-12.
inline double vibOut() {
  static const double k = knob("PJ_VIB_OUT", 1);
  return k;
}

}  // namespace pajupilli
