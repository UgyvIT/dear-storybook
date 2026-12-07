#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <numbers>

#include <gtest/gtest.h>

#include "dsb_det_math.h"

namespace dsb::det {
namespace {

constexpr double kInf = std::numeric_limits<double>::infinity();
constexpr double kPi = std::numbers::pi;

// Distance in representable doubles between two finite values of the same sign.
std::uint64_t UlpDistance(double a, double b) {
  if (a == b) {
    return 0;
  }
  if (std::signbit(a) != std::signbit(b)) {
    return std::numeric_limits<std::uint64_t>::max();
  }
  const auto ia = std::bit_cast<std::uint64_t>(std::fabs(a));
  const auto ib = std::bit_cast<std::uint64_t>(std::fabs(b));
  return ia > ib ? ia - ib : ib - ia;
}

std::uint64_t Bits(double value) {
  return std::bit_cast<std::uint64_t>(value);
}

std::uint32_t Bits(float value) {
  return std::bit_cast<std::uint32_t>(value);
}

// Largest distance from the reference over `steps` + 1 evenly spaced points of [lo, hi].
template <class Ours, class Reference>
std::uint64_t WorstUlp(Ours ours, Reference reference, double lo, double hi, int steps = 20000) {
  std::uint64_t worst = 0;
  for (int i = 0; i <= steps; ++i) {
    const double x = lo + ((hi - lo) * i / steps);
    worst = std::max(worst, UlpDistance(ours(x), reference(x)));
  }
  return worst;
}

TEST(DetMath, SinMatchesLibm) {
  const auto sin = [](double x) { return Sin(x); };
  const auto reference = [](double x) { return std::sin(x); };
  EXPECT_LE(WorstUlp(sin, reference, -10.0, 10.0), 3U);
  EXPECT_LE(WorstUlp(sin, reference, -1.0e6, 1.0e6), 3U);
}

TEST(DetMath, CosMatchesLibm) {
  const auto cos = [](double x) { return Cos(x); };
  const auto reference = [](double x) { return std::cos(x); };
  EXPECT_LE(WorstUlp(cos, reference, -10.0, 10.0), 3U);
  EXPECT_LE(WorstUlp(cos, reference, -1.0e5, 1.0e5), 3U);
}

TEST(DetMath, AtanAndAcosMatchLibm) {
  EXPECT_LE(WorstUlp([](double x) { return Atan(x); }, [](double x) { return std::atan(x); },
                     -100.0, 100.0),
            3U);
  EXPECT_LE(
      WorstUlp([](double x) { return Acos(x); }, [](double x) { return std::acos(x); }, -1.0, 1.0),
      3U);
}

TEST(DetMath, Atan2MatchesLibmAroundACircle) {
  EXPECT_LE(WorstUlp([](double a) { return Atan2(3.7 * std::sin(a), 3.7 * std::cos(a)); },
                     [](double a) { return std::atan2(3.7 * std::sin(a), 3.7 * std::cos(a)); },
                     -3.14, 3.14),
            3U);
}

TEST(DetMath, ExpAndLogMatchLibm) {
  EXPECT_LE(WorstUlp([](double x) { return Exp(x); }, [](double x) { return std::exp(x); }, -700.0,
                     700.0),
            2U);
  EXPECT_LE(
      WorstUlp([](double x) { return Log(x); }, [](double x) { return std::log(x); }, 1.0e-6, 10.0),
      2U);
  EXPECT_LE(
      WorstUlp([](double x) { return Log(x); }, [](double x) { return std::log(x); }, 1.0, 1.0e300),
      2U);
}

TEST(DetMath, FloatPowStaysWithinOneUnitOfPowf) {
  for (const float x : {0.01F, 0.5F, 1.5F, 2.0F, 10.0F, 99.0F}) {
    for (const float y : {-8.0F, -1.5F, -0.25F, 0.3F, 1.0F, 2.5F, 7.0F}) {
      const auto ours = std::bit_cast<std::int32_t>(Pow(x, y));
      const auto reference = std::bit_cast<std::int32_t>(std::pow(x, y));
      EXPECT_LE(std::abs(ours - reference), 1) << x << "^" << y;
    }
  }
}

TEST(DetMath, FloatOverloadsRoundTheDoubleResult) {
  EXPECT_EQ(Sin(0.7F), static_cast<float>(Sin(static_cast<double>(0.7F))));
  EXPECT_EQ(Cos(0.7F), static_cast<float>(Cos(static_cast<double>(0.7F))));
  EXPECT_EQ(Acos(0.7F), static_cast<float>(Acos(static_cast<double>(0.7F))));
  EXPECT_EQ(Log(0.7F), static_cast<float>(Log(static_cast<double>(0.7F))));
}

TEST(DetMath, HandlesSpecialSinCosValues) {
  EXPECT_EQ(Sin(0.0), 0.0);
  EXPECT_TRUE(std::signbit(Sin(-0.0)));
  EXPECT_EQ(Sin(1.0e-10), 1.0e-10);  // tiny arguments are their own sine
  EXPECT_EQ(Cos(0.0), 1.0);
  EXPECT_TRUE(std::isnan(Sin(kInf)));
  EXPECT_TRUE(std::isnan(Cos(-kInf)));
  EXPECT_TRUE(std::isnan(Sin(std::nan(""))));
}

TEST(DetMath, HandlesAtan2Quadrants) {
  EXPECT_DOUBLE_EQ(Atan2(1.0, 1.0), kPi / 4);
  EXPECT_DOUBLE_EQ(Atan2(1.0, -1.0), 3 * kPi / 4);
  EXPECT_DOUBLE_EQ(Atan2(-1.0, -1.0), -3 * kPi / 4);
  EXPECT_DOUBLE_EQ(Atan2(-1.0, 1.0), -kPi / 4);
  EXPECT_EQ(Atan2(2.0, 0.0), kPi / 2);
  EXPECT_EQ(Atan2(-2.0, 0.0), -kPi / 2);
}

TEST(DetMath, HandlesAtan2SignedZerosAndInfinities) {
  EXPECT_EQ(Bits(Atan2(0.0, 0.0)), Bits(0.0));
  EXPECT_EQ(Bits(Atan2(-0.0, 0.0)), Bits(-0.0));
  EXPECT_EQ(Atan2(0.0, -0.0), kPi);
  EXPECT_EQ(Atan2(-0.0, -0.0), -kPi);
  EXPECT_EQ(Atan2(0.0, -1.0), kPi);
  EXPECT_EQ(Atan2(-0.0, -1.0), -kPi);
  EXPECT_DOUBLE_EQ(Atan2(kInf, kInf), kPi / 4);
  EXPECT_DOUBLE_EQ(Atan2(-kInf, -kInf), -3 * kPi / 4);
  EXPECT_DOUBLE_EQ(Atan(kInf), kPi / 2);
}

TEST(DetMath, HandlesAcosDomain) {
  EXPECT_EQ(Acos(1.0), 0.0);
  EXPECT_DOUBLE_EQ(Acos(-1.0), kPi);
  EXPECT_DOUBLE_EQ(Acos(0.0), kPi / 2);
  EXPECT_TRUE(std::isnan(Acos(1.0000001)));
  EXPECT_TRUE(std::isnan(Acos(std::nan(""))));
}

TEST(DetMath, HandlesExpAndLogLimits) {
  EXPECT_EQ(Exp(0.0), 1.0);
  EXPECT_EQ(Exp(1000.0), kInf);
  EXPECT_EQ(Exp(-1000.0), 0.0);
  EXPECT_EQ(Log(1.0), 0.0);
  EXPECT_EQ(Log(0.0), -kInf);
  EXPECT_EQ(Log(kInf), kInf);
  EXPECT_TRUE(std::isnan(Log(-1.0)));
  EXPECT_DOUBLE_EQ(Log(std::numeric_limits<double>::denorm_min()), -744.4400719213812);
}

TEST(DetMath, PowIsExactForRepresentableIntegerPowers) {
  EXPECT_EQ(Pow(2.0, 10.0), 1024.0);
  EXPECT_EQ(Pow(10.0, 22.0), 1.0e22);
  EXPECT_EQ(Pow(1.5, 2.0), 2.25);
  EXPECT_EQ(Pow(3.0, -2.0), 1.0 / 9.0);
  EXPECT_EQ(Pow(2.0, -1074.0), std::numeric_limits<double>::denorm_min());
  EXPECT_EQ(Pow(10.0, 400.0), kInf);
  EXPECT_EQ(Pow(10.0, -400.0), 0.0);
}

TEST(DetMath, HandlesPowSpecialCases) {
  EXPECT_EQ(Pow(-2.0, 3.0), -8.0);
  EXPECT_EQ(Pow(-2.0, 2.0), 4.0);
  EXPECT_TRUE(std::isnan(Pow(-2.0, 0.5)));
  EXPECT_EQ(Pow(0.0, -1.0), kInf);
  EXPECT_EQ(Pow(-0.0, -1.0), -kInf);
  EXPECT_EQ(Bits(Pow(-0.0, 3.0)), Bits(-0.0));
  EXPECT_EQ(Pow(0.0, 2.0), 0.0);
  EXPECT_EQ(Pow(std::nan(""), 0.0), 1.0);
  EXPECT_EQ(Pow(1.0, std::nan("")), 1.0);
  EXPECT_EQ(Pow(-1.0, kInf), 1.0);
  EXPECT_EQ(Pow(0.5, kInf), 0.0);
  EXPECT_EQ(Pow(2.0, kInf), kInf);
  EXPECT_EQ(Pow(-2.0, kInf), kInf);  // infinity is even
  EXPECT_EQ(Pow(-0.5, kInf), 0.0);
  EXPECT_EQ(Pow(-kInf, 3.0), -kInf);
  EXPECT_EQ(Bits(Pow(-kInf, -3.0)), Bits(-0.0));
  EXPECT_EQ(Pow(-3.0, 1.0e300), kInf);  // huge exponents are even integers
}

// Snapshots depend on these bits. A change here means every baseline that draws arcs, circles
// or logarithmic sliders may change: update deliberately, never to make the test pass.
TEST(DetMath, ProducesPinnedBitPatterns) {
  EXPECT_EQ(Bits(Sin(1.0)), 0x3FEAED548F090CEEULL);
  EXPECT_EQ(Bits(Cos(1.0)), 0x3FE14A280FB5068CULL);
  EXPECT_EQ(Bits(Sin(100000.0)), 0x3FA24DAA9C527E96ULL);
  EXPECT_EQ(Bits(Atan(0.5)), 0x3FDDAC670561BB50ULL);
  EXPECT_EQ(Bits(Atan2(1.0, -2.0)), 0x40056C6E7397F5AEULL);
  EXPECT_EQ(Bits(Acos(0.3)), 0x3FF441F5ECBEEF58ULL);
  EXPECT_EQ(Bits(Exp(-2.5)), 0x3FB50385C094F425ULL);
  EXPECT_EQ(Bits(Log(10.0)), 0x40026BB1BBB55516ULL);
  EXPECT_EQ(Bits(Pow(1.7, 3.3)), 0x40170B0A6F6ECCFAULL);
  EXPECT_EQ(Bits(Sin(0.5F)), 0x3EF57744U);
  EXPECT_EQ(Bits(Cos(2.0F)), 0xBED51133U);
  EXPECT_EQ(Bits(Atan2(-1.0F, 3.0F)), 0xBEA4BC7DU);
  EXPECT_EQ(Bits(Pow(10.0F, 0.25F)), 0x3FE39EA9U);
}

}  // namespace
}  // namespace dsb::det
