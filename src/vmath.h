// The C library's vector versions of the elementary functions (glibc's libmvec: sixteen floats
// or eight doubles a call), for loops over arrays.
//
// The compiler uses them by itself only under -ffast-math whole (__FAST_MATH__); this project
// builds with -fno-finite-math-only (the output guard's NaN checks), which switches that off. So
// the functions are declared here again with their vector versions, as <math.h> itself would
// have: a loop `for (i...) y[i] = pajupilli::vexpf(x[i]);` then becomes calls of 16 at a time.
// Within ~1 ulp of the scalar functions (not the same bits).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#if defined(__GNUC__) && !defined(__clang__)
extern "C" {
__attribute__((simd("notinbranch"))) float expf(float) noexcept;
__attribute__((simd("notinbranch"))) float tanhf(float) noexcept;
__attribute__((simd("notinbranch"))) float expm1f(float) noexcept;
__attribute__((simd("notinbranch"))) float sinf(float) noexcept;
__attribute__((simd("notinbranch"))) float cosf(float) noexcept;
}
#endif

namespace pajupilli {
namespace math {
inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kSqrt2 = 1.41421356237309504880;
inline constexpr double kLn2 = 0.69314718055994530942;
}  // namespace math
// tanh by one exponential (the library's goes by expm1 and takes three times as long): within
// 2e-16 of it; small arguments by their series (the quotient would lose their last digits).
inline double fastTanh(double x) {
  const double a = std::fabs(x);
  if (a < 0.02) {
    const double x2 = x * x;
    return x * (1 + x2 * (-1.0 / 3 + x2 * (2.0 / 15 + x2 * (-17.0 / 315))));
  }
  if (a > 19) return x > 0 ? 1.0 : -1.0;
  const double e = std::exp(2 * x);
  return (e - 1) / (e + 1);
}
// 2^(k/64), k = 0..63 (the bits): the table of tableTanh and of the synths' ladder (src/lead.cc).
inline constexpr uint64_t kExp2Tab[64] = {
    0x3ff0000000000000ull, 0x3ff02c9a3e778061ull, 0x3ff059b0d3158574ull, 0x3ff0874518759bc8ull,
    0x3ff0b5586cf9890full, 0x3ff0e3ec32d3d1a2ull, 0x3ff11301d0125b51ull, 0x3ff1429aaea92de0ull,
    0x3ff172b83c7d517bull, 0x3ff1a35beb6fcb75ull, 0x3ff1d4873168b9aaull, 0x3ff2063b88628cd6ull,
    0x3ff2387a6e756238ull, 0x3ff26b4565e27cddull, 0x3ff29e9df51fdee1ull, 0x3ff2d285a6e4030bull,
    0x3ff306fe0a31b715ull, 0x3ff33c08b26416ffull, 0x3ff371a7373aa9cbull, 0x3ff3a7db34e59ff7ull,
    0x3ff3dea64c123422ull, 0x3ff4160a21f72e2aull, 0x3ff44e086061892dull, 0x3ff486a2b5c13cd0ull,
    0x3ff4bfdad5362a27ull, 0x3ff4f9b2769d2ca7ull, 0x3ff5342b569d4f82ull, 0x3ff56f4736b527daull,
    0x3ff5ab07dd485429ull, 0x3ff5e76f15ad2148ull, 0x3ff6247eb03a5585ull, 0x3ff6623882552225ull,
    0x3ff6a09e667f3bcdull, 0x3ff6dfb23c651a2full, 0x3ff71f75e8ec5f74ull, 0x3ff75feb564267c9ull,
    0x3ff7a11473eb0187ull, 0x3ff7e2f336cf4e62ull, 0x3ff82589994cce13ull, 0x3ff868d99b4492edull,
    0x3ff8ace5422aa0dbull, 0x3ff8f1ae99157736ull, 0x3ff93737b0cdc5e5ull, 0x3ff97d829fde4e50ull,
    0x3ff9c49182a3f090ull, 0x3ffa0c667b5de565ull, 0x3ffa5503b23e255dull, 0x3ffa9e6b5579fdbfull,
    0x3ffae89f995ad3adull, 0x3ffb33a2b84f15fbull, 0x3ffb7f76f2fb5e47ull, 0x3ffbcc1e904bc1d2ull,
    0x3ffc199bdd85529cull, 0x3ffc67f12e57d14bull, 0x3ffcb720dcef9069ull, 0x3ffd072d4a07897cull,
    0x3ffd5818dcfba487ull, 0x3ffda9e603db3285ull, 0x3ffdfc97337b9b5full, 0x3ffe502ee78b3ff6ull,
    0x3ffea4afa2a490daull, 0x3ffefa1bee615a27ull, 0x3fff50765b6e4540ull, 0x3fffa7c1819e90d8ull,
};
// tanh without a call: e = exp(2 x) as 2^(k/64) from the table times a short polynomial of the rest (|r| < ln 2 /
// 128), tanh = (e - 1) / (e + 1) with e - 1 kept whole (small arguments keep their digits); within ~2e-16 of tanh in
// absolute terms, no branch; a NaN stays a NaN. A third of fastTanh's time (the library's exp is a call).
inline double tableTanh(double x) {
  x = std::min(std::max(x, -19.0), 19.0);
  const double kd = std::nearbyint(x * (128 / math::kLn2));
  const double r = 2 * x - kd * (math::kLn2 / 64);
  const int64_t ki = int64_t(kd);
  const uint64_t bits = kExp2Tab[ki & 63] + (uint64_t(ki >> 6) << 52);
  double s;
  std::memcpy(&s, &bits, sizeof s);
  const double r2 = r * r;
  const double q = r + r2 * ((0.5 + r * (1.0 / 6)) + r2 * (1.0 / 24 + r * (1.0 / 120)));
  const double em1 = (s - 1) + s * q;
  return em1 / (em1 + 2);
}
// x^y by a logarithm and an exponential: half the time of the library's pow (which carries
// extra digits through for its last bit), within ~1e-15 of it for the exponents used here. A
// constant base costs one exp (its logarithm is folded). Bases not above zero go to pow.
template <class A, class B>
inline auto fastPow(A x, B y) -> decltype(std::pow(x, y)) {
  const decltype(std::pow(x, y)) a = x, b = y;  // float stays float, as with pow
  return a > 0 ? std::exp(b * std::log(a)) : std::pow(a, b);
}
inline float vexpf(float x) { return ::expf(x); }
inline float vtanhf(float x) { return ::tanhf(x); }
inline float vexpm1f(float x) { return ::expm1f(x); }
inline float vsinf(float x) { return ::sinf(x); }
inline float vcosf(float x) { return ::cosf(x); }
}  // namespace pajupilli
