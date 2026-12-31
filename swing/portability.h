// Included before every file of the WebAssembly build: what libstdc++ and gcc on x86 give pajupilli's sources and libc++ and clang do not.
#pragma once
#include <math.h>
#include <cmath>
#include <vector>
#ifdef _LIBCPP_VERSION
namespace std {
inline double cyl_bessel_j(double n, double x) { return ::jn(int(::lround(n)), x); }  // (src/membrane.cc: whole orders only)
// (src/plate.cc: whole orders only. The power series: all its terms are positive, so it loses nothing; about x terms.)
inline double cyl_bessel_i(double n, double x) {
  const double h = 0.5 * x, h2 = h * h;
  double term = 1;
  for (int k = 1; k <= int(::lround(n)); ++k) term *= h / k;
  double sum = term;
  for (int k = 1; k < 4000 && term > 1e-17 * sum; ++k) term *= h2 / (k * (k + ::lround(n))), sum += term;
  return sum;
}
}
#endif
#if defined(__clang__)
// (src/puhuja/string.cc: gcc's shuffle of one vector's lanes by another's numbers; those are constants there, so it becomes one instruction)
template <class V, class M> inline V __builtin_shuffle(V x, M from) {
  constexpr int kLanes = int(sizeof(V) / sizeof(x[0]));
  V y = x;
  for (int l = 0; l < kLanes; ++l) y[l] = x[from[l] & (kLanes - 1)];
  return y;
}
template <class V, class M> inline V __builtin_shuffle(V a, V b, M from) {  // (of two vectors' lanes, the second's numbered on from the first's)
  constexpr int kLanes = int(sizeof(V) / sizeof(a[0]));
  V y = a;
  for (int l = 0; l < kLanes; ++l) y[l] = from[l] & kLanes ? b[from[l] & (kLanes - 1)] : a[from[l] & (kLanes - 1)];
  return y;
}
#endif
#ifdef __EMSCRIPTEN__
#define target_clones(...)  // (src/puhuja's folds: one version for each x86 processor; here there is one processor)
#define asm(...) ((void)0)  // (src/brush.cc: an empty barrier in x86's terms, against another rounding of the last bit)
#endif
