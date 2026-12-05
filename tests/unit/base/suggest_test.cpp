#include "dsb/base/suggest.h"

#include <array>
#include <string_view>

#include <gtest/gtest.h>

namespace dsb {
namespace {

TEST(EditDistance, CountsInsertionsDeletionsAndSubstitutions) {
  EXPECT_EQ(EditDistance("", ""), 0U);
  EXPECT_EQ(EditDistance("dark", "dark"), 0U);
  EXPECT_EQ(EditDistance("dark", "dank"), 1U);
  EXPECT_EQ(EditDistance("dark", "dar"), 1U);
  EXPECT_EQ(EditDistance("kitten", "sitting"), 3U);
  EXPECT_EQ(EditDistance("", "abc"), 3U);
}

TEST(EditDistance, CountsAdjacentTranspositionAsOneEdit) {
  EXPECT_EQ(EditDistance("stroy", "story"), 1U);
  EXPECT_EQ(EditDistance("dark", "drak"), 1U);
  EXPECT_EQ(EditDistance("ca", "abc"), 3U);  // no repeated edits of the same substring
}

TEST(EditDistance, IgnoresAsciiCase) {
  EXPECT_EQ(EditDistance("Compact", "compact"), 0U);
}

TEST(SuggestClosest, FindsTheNearestPlausibleCandidate) {
  constexpr std::array<std::string_view, 3> kDensities{"compact", "normal", "spacious"};
  EXPECT_EQ(SuggestClosest("compakt", kDensities), "compact");
  EXPECT_EQ(SuggestClosest("spacous", kDensities), "spacious");
}

TEST(SuggestClosest, ReturnsNothingForUnrelatedWords) {
  constexpr std::array<std::string_view, 2> kThemes{"dark", "light"};
  EXPECT_FALSE(SuggestClosest("purple", kThemes).has_value());
  EXPECT_FALSE(SuggestClosest("x", std::span<const std::string_view>{}).has_value());
}

TEST(SuggestClosest, HonoursAnExplicitDistanceLimit) {
  constexpr std::array<std::string_view, 1> kNames{"maxWidth"};
  EXPECT_FALSE(SuggestClosest("width", kNames, 2).has_value());
  EXPECT_EQ(SuggestClosest("width", kNames, 3), "maxWidth");
}

}  // namespace
}  // namespace dsb
