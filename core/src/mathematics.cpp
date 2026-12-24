#include "forma/mathematics.hpp"
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#endif

namespace forma {
namespace {
constexpr double kLn2High = 0x1.62e42fee00000p-1;   // ln2 split in two so the subtraction is exact
constexpr double kLn2Low = 0x1.a39ef35793c76p-33;
double scale2(double x, int k) {  // x * 2^k for |k| <= 1023
    return x * std::bit_cast<double>(static_cast<std::uint64_t>(1023 + k) << 52);
}
}  // namespace

double det_exp(double x) {
    if (std::isnan(x)) return x;
    if (x > 709.7) return std::numeric_limits<double>::infinity();
    if (x < -708.3) return 0;
    const double k = std::floor(x * 1.4426950408889634 + 0.5);
    const double r = (x - k * kLn2High) - k * kLn2Low;  // |r| <= ln2/2
    double p = 1;                                         // Taylor series up to r^13, Horner form
    for (int n = 13; n >= 1; --n) p = 1 + r * p / n;
    const int ki = static_cast<int>(k);
    return ki == 1024 ? scale2(p, 1023) * 2 : scale2(p, ki);
}

double det_log(double x) {
    if (std::isnan(x) || x < 0) return std::numeric_limits<double>::quiet_NaN();
    if (x == 0) return -std::numeric_limits<double>::infinity();
    if (std::isinf(x)) return x;
    int e = 0;
    if (x < std::numeric_limits<double>::min()) { x *= 0x1p54; e = -54; }
    const auto b = std::bit_cast<std::uint64_t>(x);
    e += static_cast<int>(b >> 52) - 1023;
    double m = std::bit_cast<double>((b & 0xfffffffffffffULL) | (1023ULL << 52));  // 1 <= m < 2
    if (m > 1.4142135623730951) { m /= 2; ++e; }
    const double s = (m - 1) / (m + 1), s2 = s * s;  // ln m = 2(s + s^3/3 + s^5/5 + ...)
    double p = 0;
    for (int n = 23; n >= 3; n -= 2) p = (p + 1.0 / n) * s2;
    return e * kLn2High + (2 * s + (2 * s * p + e * kLn2Low));
}

double det_sqrt(double x) {
#if defined(__SSE2__) || defined(_M_X64)
    return _mm_cvtsd_f64(_mm_sqrt_sd(_mm_setzero_pd(), _mm_set_sd(x)));   // rounding guaranteed by IEEE 754
#else
    return __builtin_sqrt(x);                                             // WASM and ARM: a single instruction, also exact
#endif
}

double det_pow(double a, double b) {
    if (b == 0) return 1;
    if (a == 0) return b > 0 ? 0 : std::numeric_limits<double>::infinity();
    return det_exp(b * det_log(a));
}
}  // namespace forma
