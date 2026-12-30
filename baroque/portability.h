// Included before every file of the WebAssembly build: what libstdc++ and gcc on x86 give pajupilli's sources and libc++ and clang do not.
#pragma once
#include <math.h>
#include <cmath>
#include <vector>
#include <iterator>
#include <cstdint>
#include <unistd.h>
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
#ifdef __EMSCRIPTEN__
// (WebAssembly has no fused multiply-add: written so, the loops of src/bass.cc are vectorised)
#define __builtin_fmaf(a, b, c) ((a) * (b) + (c))
#define __builtin_fma(a, b, c) ((a) * (b) + (c))
#define asm(...) ((void)0)  // (src/brush.cc: an empty barrier in x86's terms, against another rounding of the last bit)
#endif
