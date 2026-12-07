#include "dsb/base/random.h"

#include <array>
#include <cstdint>
#include <set>
#include <span>

#include <gtest/gtest.h>

namespace dsb {
namespace {

TEST(Random, ProducesAPinnedSequenceForAGivenSeed) {
  // SplitMix64 reference values for seed 0; pins the implementation across platforms.
  Random random(0);
  EXPECT_EQ(random.NextU64(), 0xE220A8397B1DCDAFULL);
  EXPECT_EQ(random.NextU64(), 0x6E789E6AA1B965F4ULL);
  EXPECT_EQ(random.NextU64(), 0x06C45D188009454FULL);
}

TEST(Random, SameSeedSameSequence) {
  Random a(42);
  Random b(42);
  for (int i = 0; i < 100; ++i) {
    EXPECT_EQ(a.NextU64(), b.NextU64());
  }
}

TEST(Random, NextIntStaysWithinInclusiveBoundsAndCoversThem) {
  Random random;
  std::set<long long> seen;
  for (int i = 0; i < 1000; ++i) {
    const long long value = random.NextInt(-2, 2);
    ASSERT_GE(value, -2);
    ASSERT_LE(value, 2);
    seen.insert(value);
  }
  EXPECT_EQ(seen.size(), 5U);
}

TEST(Random, NextIntHandlesDegenerateAndExtremeRanges) {
  Random random;
  EXPECT_EQ(random.NextInt(7, 7), 7);
  // The full range, whose size does not fit 64 bits: its draws still fall on both sides of 0.
  std::set<long long> draws;
  for (int i = 0; i < 16; ++i) {
    draws.insert(random.NextInt(INT64_MIN, INT64_MAX));
  }
  EXPECT_EQ(draws.size(), 16U);
  EXPECT_LT(*draws.begin(), 0);
  EXPECT_GT(*draws.rbegin(), 0);
}

TEST(Random, NextDoubleIsInUnitInterval) {
  Random random(7);
  for (int i = 0; i < 1000; ++i) {
    const double value = random.NextDouble();
    ASSERT_GE(value, 0.0);
    ASSERT_LT(value, 1.0);
  }
}

TEST(Random, NextBoolRespectsExtremeProbabilities) {
  Random random;
  for (int i = 0; i < 100; ++i) {
    EXPECT_FALSE(random.NextBool(0.0));
    EXPECT_TRUE(random.NextBool(1.0));
    EXPECT_TRUE(random.NextBool(2.0));
  }
}

TEST(Random, PickReturnsElementsOfTheSpan) {
  Random random;
  const std::array<int, 3> items{10, 20, 30};
  for (int i = 0; i < 50; ++i) {
    const int picked = random.Pick(std::span<const int>(items));
    EXPECT_TRUE(picked == 10 || picked == 20 || picked == 30);
  }
}

}  // namespace
}  // namespace dsb
