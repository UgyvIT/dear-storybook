#include "dsb/describe/color_text.h"

#include <limits>
#include <optional>

#include <gtest/gtest.h>

namespace dsb::describe {
namespace {

TEST(FormatHexColor, OmitsAlphaWhenOpaque) {
  EXPECT_EQ(FormatHexColor({1.0F, 0.0F, 0.5F, 1.0F}), "#FF0080");
}

TEST(FormatHexColor, AppendsAlphaWhenTranslucent) {
  EXPECT_EQ(FormatHexColor({0.0F, 0.0F, 0.0F, 0.5F}), "#00000080");
}

TEST(FormatHexColor, ClampsChannelsOutsideTheUnitRange) {
  EXPECT_EQ(FormatHexColor({2.0F, -1.0F, 0.0F, 1.0F}), "#FF0000");
}

// std::clamp lets NaN through, and std::lround of it is unspecified: where long has 32 bits, as
// on Windows, it came out as INT_MIN and printed "#-80000000".
TEST(FormatHexColor, TakesANanChannelForNone) {
  constexpr float kNan = std::numeric_limits<float>::quiet_NaN();
  EXPECT_EQ(FormatHexColor({kNan, 1.0F, 0.0F, 1.0F}), "#00FF00");
}

TEST(ParseHexColor, ParsesBothLengthsAndCases) {
  EXPECT_EQ(ParseHexColor("#ff0000"), (Color4{1.0F, 0.0F, 0.0F, 1.0F}));
  const std::optional<Color4> parsed = ParseHexColor("#00FF0080");
  ASSERT_TRUE(parsed.has_value());
  const Color4 translucent = parsed.value_or(Color4{});
  EXPECT_FLOAT_EQ(translucent.g, 1.0F);
  EXPECT_FLOAT_EQ(translucent.a, 128.0F / 255.0F);
}

TEST(ParseHexColor, RejectsMalformedText) {
  EXPECT_FALSE(ParseHexColor("ff0000").has_value());
  EXPECT_FALSE(ParseHexColor("#ff00").has_value());
  EXPECT_FALSE(ParseHexColor("#gg0000").has_value());
  EXPECT_FALSE(ParseHexColor("").has_value());
}

TEST(HexColor, RoundTripsEightBitColours) {
  EXPECT_EQ(FormatHexColor(ParseHexColor("#6B8CFF").value_or(Color4{})), "#6B8CFF");
  EXPECT_EQ(FormatHexColor(ParseHexColor("#12345678").value_or(Color4{})), "#12345678");
}

}  // namespace
}  // namespace dsb::describe
