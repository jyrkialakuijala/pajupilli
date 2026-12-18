// Every model idea is a knob: an environment variable with a default.
#pragma once

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <set>
#include <string>

namespace pajupilli {

// A number; also "on", "true", "yes" (1), "off", "false", "no" (0) and "auto" (the default), for the knobs that are
// read as words elsewhere. Anything else (a typo, "abc", "475Hz") was read as 0 by atof without a word, which turned
// a feature off or put 0 where a model divides: it is now said once for each knob, and the default used.
inline double knob(const char* name, double def) {
  const char* v = std::getenv(name);
  if (!v || !*v) return def;
  char* end = nullptr;
  const double x = std::strtod(v, &end);
  while (end != v && *end && std::isspace(static_cast<unsigned char>(*end))) ++end;
  if (end != v && !*end && std::isfinite(x)) return x;  // ("nan" and "inf" are numbers to strtod, not to a model)
  if (std::strcmp(v, "on") == 0 || std::strcmp(v, "true") == 0 || std::strcmp(v, "yes") == 0) return 1;
  if (std::strcmp(v, "off") == 0 || std::strcmp(v, "false") == 0 || std::strcmp(v, "no") == 0) return 0;
  if (std::strcmp(v, "auto") == 0) return def;
  static std::mutex mu;
  static std::set<std::string> said;
  std::lock_guard<std::mutex> lock(mu);
  if (said.insert(name).second) std::fprintf(stderr, "%s=%s is not a number: the default %g used\n", name, v, def);
  return def;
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
