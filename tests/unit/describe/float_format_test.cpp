#include "dsb/describe/detail/float_format.h"

#include <gtest/gtest.h>

namespace dsb::describe::detail {
namespace {

TEST(ShortestFloat, ReturnsTheDecimalTheAuthorWrote) {
  EXPECT_EQ(ShortestFloat(0.42F), 0.42);
  EXPECT_EQ(ShortestFloat(140.0F), 140.0);
  EXPECT_EQ(ShortestFloat(-0.1F), -0.1);
}

TEST(ShortestFloat, ConvertsBackToTheSameFloat) {
  for (const float value : {0.1F, 1.0F / 3.0F, 3.4e38F, 1e-38F, 123456.789F}) {
    EXPECT_EQ(static_cast<float>(ShortestFloat(value)), value);
  }
}

TEST(FormatFloat, UsesTheShortestRoundTripSpelling) {
  EXPECT_EQ(FormatFloat(0.42F), "0.42");
  EXPECT_EQ(FormatFloat(140.0F), "140");
  EXPECT_EQ(FormatFloat(1e-7F), "1e-07");
}

TEST(FormatDouble, UsesTheShortestRoundTripSpelling) {
  EXPECT_EQ(FormatDouble(0.1), "0.1");
  EXPECT_EQ(FormatDouble(2.5), "2.5");
}

}  // namespace
}  // namespace dsb::describe::detail
