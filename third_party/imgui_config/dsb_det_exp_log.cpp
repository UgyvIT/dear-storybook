// Exp, Log and Pow of dsb_det_math.h.

#include <array>
#include <cmath>
#include <numbers>

#include "dsb_det_math.h"
#include "dsb_det_math_detail.h"

namespace dsb::det {
namespace {

using detail::Horner;
using detail::kInfinity;
using detail::kNaN;

// ln 2 in two parts; the first has 32 significant bits, so k * part is exact for |k| < 2^21.
constexpr double kLn2Hi = 0.6931471803691238;  // NOLINT(modernize-use-std-numbers): the high part
constexpr double kLn2Lo = 1.9082149292705877e-10;
constexpr double kInvLn2 = std::numbers::log2e;
constexpr double kSqrtHalf = 0.7071067811865476;

constexpr double kExpOverflow = 709.782712893384;  // ln(DBL_MAX)
constexpr double kExpUnderflow = -746.0;           // below every subnormal

// 1 / n! for n = 0..13: e^r on |r| <= ln(2)/2, first omitted term below 5e-18.
constexpr std::array kExpTerms{1.0,
                               1.0,
                               0.5,
                               0.16666666666666666,
                               0.041666666666666664,
                               0.008333333333333333,
                               0.001388888888888889,
                               0.0001984126984126984,
                               2.48015873015873e-05,
                               2.7557319223985893e-06,
                               2.755731922398589e-07,
                               2.505210838544172e-08,
                               2.08767569878681e-09,
                               1.6059043836821613e-10};

// 1 / (2k+1) for k = 1..10: 2 atanh(s) for |s| <= 0.1716, first omitted term below 1e-18.
constexpr std::array kAtanhTerms{0.3333333333333333,  0.2,
                                 0.14285714285714285, 0.1111111111111111,
                                 0.09090909090909091, 0.07692307692307693,
                                 0.06666666666666667, 0.058823529411764705,
                                 0.05263157894736842, 0.047619047619047616};

// log(m) = 2 atanh(s) with s = (m - 1) / (m + 1), for m in [sqrt(1/2), sqrt(2)).
double LogKernel(double m) noexcept {
  const double s = (m - 1.0) / (m + 1.0);
  const double s2 = s * s;
  return (2.0 * s) + (2.0 * s * s2 * Horner(s2, kAtanhTerms));
}

// Every double of at least 2^53 is an even integer.
constexpr double kFirstEvenOnly = 0x1p53;
// Integer exponents up to this use exact binary exponentiation.
constexpr double kMaxIntegerExponent = 64.0;

bool IsInteger(double y) noexcept {
  return std::floor(y) == y;
}

bool IsOddInteger(double y) noexcept {
  return IsInteger(y) && std::fabs(y) < kFirstEvenOnly && std::fmod(y, 2.0) != 0.0;
}

// x^n for an integer 1 <= n <= 64 by repeated squaring. Every partial product is a power x^j
// with j <= n, so the result is exact whenever x^n is representable, as libm guarantees
// (pow(2, 10) == 1024).
double IntegerPower(double x, double n) noexcept {
  auto remaining = static_cast<unsigned>(n);
  double result = 1.0;
  double square = x;
  while (remaining != 0U) {
    if ((remaining & 1U) != 0U) {
      result *= square;
    }
    square *= square;
    remaining >>= 1U;
  }
  return result;
}

// x^y for x > 0.
double PositivePower(double x, double y) noexcept {
  if (IsInteger(y) && std::fabs(y) <= kMaxIntegerExponent) {
    const double power = IntegerPower(x, std::fabs(y));
    if (std::isnormal(power)) {
      return y > 0.0 ? power : 1.0 / power;
    }
  }
  return Exp(y * Log(x));
}

}  // namespace

double Exp(double x) noexcept {
  if (std::isnan(x)) {
    return x;
  }
  if (x > kExpOverflow) {
    return kInfinity;
  }
  if (x < kExpUnderflow) {
    return 0.0;
  }
  const double k = detail::NearestInteger(x * kInvLn2);
  const double r = (x - (k * kLn2Hi)) - (k * kLn2Lo);
  return std::ldexp(Horner(r, kExpTerms), static_cast<int>(k));
}

double Log(double x) noexcept {
  if (std::isnan(x) || x < 0.0) {
    return kNaN;
  }
  if (x == 0.0) {
    return -kInfinity;
  }
  if (std::isinf(x)) {
    return x;
  }
  int exponent = 0;
  double m = std::frexp(x, &exponent);  // m in [0.5, 1)
  if (m < kSqrtHalf) {
    m *= 2.0;
    --exponent;
  }
  const double e = exponent;
  return (e * kLn2Hi) + (LogKernel(m) + (e * kLn2Lo));
}

double Pow(double x, double y) noexcept {
  if (y == 0.0 || x == 1.0) {
    return 1.0;
  }
  if (std::isnan(x) || std::isnan(y)) {
    return x + y;
  }
  if (x == -1.0 && std::isinf(y)) {
    return 1.0;
  }
  const bool odd = IsOddInteger(y);
  if (x == 0.0) {
    const double magnitude = y > 0.0 ? 0.0 : kInfinity;
    return odd ? std::copysign(magnitude, x) : magnitude;
  }
  if (x < 0.0 && !IsInteger(y)) {
    return kNaN;
  }
  const double magnitude = PositivePower(std::fabs(x), y);
  return x < 0.0 && odd ? -magnitude : magnitude;
}

}  // namespace dsb::det
