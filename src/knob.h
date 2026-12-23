// Every model idea is a knob: an environment variable with a default.
#pragma once

#if (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__) || defined(_M_FP_FAST)
#error "build with -fno-finite-math-only (GCC/Clang) or /fp:precise (MSVC): the whole engine relies on std::isfinite() and NaN guards"
#endif

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <set>
#include <string>

namespace pajupilli {

// Locale-independent C-locale floating-point parser (ignores host LC_NUMERIC so '.' is always the decimal point
// and ',' is never consumed as part of a number in comma-separated knob lists).
inline bool parseDoubleC(const char* s, const char** endOut, double* out) {
  if (!s) return false;
  const char* p = s;
  while (*p && std::isspace(static_cast<unsigned char>(*p))) ++p;
  if (*p == '+' && (std::isdigit(static_cast<unsigned char>(p[1])) || p[1] == '.')) ++p;
  const char* const last = p + std::strlen(p);
  double x = 0;
  const auto res = std::from_chars(p, last, x);
  if (res.ec != std::errc() || res.ptr == p) return false;
  if (endOut) *endOut = res.ptr;
  if (out) *out = x;
  return true;
}

// A number; also "on", "true", "yes" (the default where non-zero, else 1; a -1 "unset" sentinel: 1), "off", "false", "no" (0) and "auto" (the default), for the knobs that are
// read as words elsewhere. Anything else (a typo, "abc", "475Hz") was read as 0 by atof without a word, which turned
// a feature off or put 0 where a model divides: it is now said once for each knob, and the default used.
inline double knob(const char* name, double def) {
  const char* v = std::getenv(name);
  if (!v || !*v) return def;
  const char* end = nullptr;
  double x = 0;
  if (parseDoubleC(v, &end, &x)) {
    while (*end && std::isspace(static_cast<unsigned char>(*end))) ++end;
    if (!*end && std::isfinite(x)) return x;  // ("nan" and "inf" are numbers to from_chars, not to a model)
  }
  const char* a = v;
  while (*a && std::isspace(static_cast<unsigned char>(*a))) ++a;
  const char* b = a + std::strlen(a);
  while (b > a && std::isspace(static_cast<unsigned char>(b[-1]))) --b;
  std::string word(a, size_t(b - a));
  for (char& ch : word) ch = char(std::tolower(static_cast<unsigned char>(ch)));
  if (word == "on" || word == "true" || word == "yes")
    return def == -1 ? 1 : def != 0 ? def : 1;  // (on: preserves non-zero defaults including negative dB thresholds; 0 default -> 1. A -1 default is an "unset" sentinel (PJ_BELLS_FACE and its like): on sets it, as it did before 2026-12-20, not leaves it unset)
  if (word == "off" || word == "false" || word == "no") return 0;
  if (word == "auto") return def;
  static std::mutex mu;
  static std::set<std::string> said;
  std::lock_guard<std::mutex> lock(mu);
  if (said.insert(name).second) std::fprintf(stderr, "%s=%s is not a number: the default %g used\n", name, v, def);
  return def;
}

// Bounded integer knob: clamps finite double in double before casting to int so out-of-range values never trigger UB.
inline int knobInt(const char* name, int def, int lo, int hi) {
  const double v = knob(name, double(def));
  if (!std::isfinite(v)) return def;
  return int(std::lround(std::clamp(v, double(lo), double(hi))));
}

// A word that turns a switch off, for the settings read as words (auto, on, a school's name) and not by knob(): the same
// ones knob() takes (trimmed, case-insensitive).
inline bool offWord(const char* s) {
  if (!s) return false;
  while (*s && std::isspace(static_cast<unsigned char>(*s))) ++s;
  const char* e = s + std::strlen(s);
  while (e > s && std::isspace(static_cast<unsigned char>(e[-1]))) --e;
  std::string w(s, size_t(e - s));
  for (char& ch : w) ch = char(std::tolower(static_cast<unsigned char>(ch)));
  return w == "0" || w == "off" || w == "false" || w == "no";
}

// A setting read as a word: trimmed and in lower case, "" where unset.
inline std::string knobWord(const char* name) {
  const char* s = std::getenv(name);
  if (!s) return "";
  while (*s && std::isspace(static_cast<unsigned char>(*s))) ++s;
  const char* e = s + std::strlen(s);
  while (e > s && std::isspace(static_cast<unsigned char>(e[-1]))) --e;
  std::string w(s, size_t(e - s));
  for (char& ch : w) ch = char(std::tolower(static_cast<unsigned char>(ch)));
  return w;
}

// A knob that a model divides by or takes as a damping: a value under `least` (or at it, where `over`) turned its
// solver backwards, NaN for good. Refused, said once for each knob, and the default used.
inline double knobFrom(const char* name, double def, double least, bool over, const char* what) {
  const double v = knob(name, def);
  if (over ? v > least : v >= least) return v;
  static std::mutex mu;
  static std::set<std::string> said;
  std::lock_guard<std::mutex> lock(mu);
  if (said.insert(name).second)
    std::fprintf(stderr, "%s=%g: not %s (%s %g): the default %g used\n", name, v, what, over ? "over" : "at least", least, def);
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
