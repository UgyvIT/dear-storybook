// Sin, Cos, Atan, Atan2 and Acos of dsb_det_math.h.

#include <array>
#include <cmath>
#include <numbers>

#include "dsb_det_math.h"
#include "dsb_det_math_detail.h"

namespace dsb::det {
namespace {

using detail::Horner;

constexpr double kPi = std::numbers::pi;
constexpr double kHalfPi = kPi / 2.0;     // exact: a power-of-two scaling
constexpr double kQuarterPi = kPi / 4.0;  // exact
constexpr double kSixthPi = 0.5235987755982989;
constexpr double kTwoOverPi = 2.0 * std::numbers::inv_pi;  // exact
constexpr double kSqrt3 = std::numbers::sqrt3;
constexpr double kTanTwelfthPi = 0.2679491924311227;  // 2 - sqrt(3)

// Below this, sin(x) rounds to x itself (x^3 / 6 is under half an ulp), which also keeps the
// sign of -0.
constexpr double kSinIsIdentity = 0x1p-27;

// pi/2 in three parts (Cody-Waite). The first two have 33 significant bits, so k * part is
// exact for |k| < 2^20 and the reduction stays accurate for |x| up to about 1e6.
constexpr double kHalfPi1 = 1.5707963267341256;
constexpr double kHalfPi2 = 6.077100506303966e-11;
constexpr double kHalfPi3 = 2.0222662487959506e-21;

// Taylor coefficients (-1)^k / (2k+1)! for k = 1..8: sin on |r| <= pi/4, first omitted term
// below 5e-17.
constexpr std::array kSinTerms{
    -0.16666666666666666,   0.008333333333333333,   -0.0001984126984126984, 2.7557319223985893e-06,
    -2.505210838544172e-08, 1.6059043836821613e-10, -7.647163731819816e-13, 2.8114572543455206e-15};

// (-1)^k / (2k)! for k = 2..8: cos on |r| <= pi/4, first omitted term below 3e-18.
constexpr std::array kCosTerms{
    0.041666666666666664, -0.001388888888888889,   2.48015873015873e-05, -2.755731922398589e-07,
    2.08767569878681e-09, -1.1470745597729725e-11, 4.779477332387385e-14};

// (-1)^k / (2k+1) for k = 1..13: atan on |u| <= 2 - sqrt(3), first omitted term below 1e-18.
constexpr std::array kAtanTerms{-0.3333333333333333,   0.2,
                                -0.14285714285714285,  0.1111111111111111,
                                -0.09090909090909091,  0.07692307692307693,
                                -0.06666666666666667,  0.058823529411764705,
                                -0.05263157894736842,  0.047619047619047616,
                                -0.043478260869565216, 0.04,
                                -0.037037037037037035};

double SinKernel(double r) noexcept {
  const double r2 = r * r;
  return r + (r * r2 * Horner(r2, kSinTerms));
}

double CosKernel(double r) noexcept {
  const double r2 = r * r;
  return 1.0 - (0.5 * r2) + (r2 * r2 * Horner(r2, kCosTerms));
}

double AtanKernel(double u) noexcept {
  const double u2 = u * u;
  return u + (u * u2 * Horner(u2, kAtanTerms));
}

// x = quadrant * pi/2 + r with |r| <= pi/4 (plus rounding); quadrant is in 0..3.
double ReduceToQuadrant(double x, int& quadrant) noexcept {
  const double k = detail::NearestInteger(x * kTwoOverPi);
  double turn = std::fmod(k, 4.0);
  if (turn < 0.0) {
    turn += 4.0;
  }
  quadrant = static_cast<int>(turn);
  return ((x - (k * kHalfPi1)) - (k * kHalfPi2)) - (k * kHalfPi3);
}

}  // namespace

double Sin(double x) noexcept {
  if (!std::isfinite(x)) {
    return detail::kNaN;
  }
  if (std::fabs(x) < kSinIsIdentity) {
    return x;
  }
  int quadrant = 0;
  const double r = ReduceToQuadrant(x, quadrant);
  switch (quadrant) {
    case 0:
      return SinKernel(r);
    case 1:
      return CosKernel(r);
    case 2:
      return -SinKernel(r);
    default:
      return -CosKernel(r);
  }
}

double Cos(double x) noexcept {
  if (!std::isfinite(x)) {
    return detail::kNaN;
  }
  int quadrant = 0;
  const double r = ReduceToQuadrant(x, quadrant);
  switch (quadrant) {
    case 0:
      return CosKernel(r);
    case 1:
      return -SinKernel(r);
    case 2:
      return -CosKernel(r);
    default:
      return SinKernel(r);
  }
}

double Atan(double x) noexcept {
  if (std::isnan(x)) {
    return x;
  }
  const double t = std::fabs(x);
  double result = 0.0;
  if (t > 1.0) {
    result = kHalfPi - Atan(1.0 / t);
  } else if (t > kTanTwelfthPi) {
    result = kSixthPi + AtanKernel(((t * kSqrt3) - 1.0) / (t + kSqrt3));
  } else {
    result = AtanKernel(t);
  }
  return std::copysign(result, x);
}

double Atan2(double y, double x) noexcept {
  if (std::isnan(x) || std::isnan(y)) {
    return x + y;
  }
  if (std::isinf(x) && std::isinf(y)) {
    return std::copysign(x > 0.0 ? kQuarterPi : 3.0 * kQuarterPi, y);
  }
  if (x == 0.0) {
    if (y == 0.0) {
      return std::signbit(x) ? std::copysign(kPi, y) : std::copysign(0.0, y);
    }
    return std::copysign(kHalfPi, y);
  }
  const double angle = Atan(y / x);
  if (x > 0.0) {
    return angle;
  }
  return std::signbit(y) ? angle - kPi : angle + kPi;
}

double Acos(double x) noexcept {
  if (!(std::fabs(x) <= 1.0)) {
    return detail::kNaN;
  }
  return Atan2(std::sqrt((1.0 - x) * (1.0 + x)), x);
}

}  // namespace dsb::det
