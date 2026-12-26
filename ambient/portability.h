// Included before every file of the WebAssembly build: what libstdc++ gives pajupilli's sources and libc++ does not.
#pragma once
#include <math.h>
#include <cmath>
#include <vector>
#ifdef _LIBCPP_VERSION
namespace std {
inline double cyl_bessel_j(double n, double x) { return ::jn(int(::lround(n)), x); }  // (src/membrane.cc: whole orders only)
}
#endif
