#include "support/image_matchers.h"

#include <sstream>
#include <string>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace dsb::testing {
namespace {

using ::testing::Not;

constexpr Rgba8 kRed{255, 0, 0, 255};
constexpr Rgba8 kBlue{0, 0, 255, 255};

template <class Value>
std::string Explain(const ::testing::Matcher<const Image&>& matcher, const Value& value) {
  ::testing::StringMatchResultListener listener;
  (void)matcher.MatchAndExplain(value, &listener);
  return listener.str();
}

TEST(ImagePrinters, PrintPixelsRectsAndImages) {
  EXPECT_EQ(::testing::PrintToString(kRed), "rgba(255, 0, 0, 255)");
  EXPECT_EQ(::testing::PrintToString(Rect{1, 2, 3, 4}), "Rect{1, 2, 3x4}");
  EXPECT_EQ(::testing::PrintToString(Image(7, 5)), "Image 7x5");
}

TEST(ImageEq, MatchesEqualImages) {
  EXPECT_THAT(Image(2, 2, kRed), ImageEq(Image(2, 2, kRed)));
  EXPECT_THAT(Image(2, 2, kRed), Not(ImageEq(Image(2, 2, kBlue))));
}

TEST(ImageEq, ExplainsTheFirstDifference) {
  Image actual(3, 2, kRed);
  actual.At(2, 0) = kBlue;
  actual.At(0, 1) = kBlue;
  EXPECT_EQ(Explain(ImageEq(Image(3, 2, kRed)), actual),
            "which differs in 2 pixel(s), first at (2, 0): rgba(0, 0, 255, 255) instead of "
            "rgba(255, 0, 0, 255)");
}

TEST(ImageEq, ExplainsSizeDifferences) {
  EXPECT_EQ(Explain(ImageEq(Image(3, 2)), Image(2, 3)), "which is 2x3");
  EXPECT_EQ(::testing::DescribeMatcher<const Image&>(ImageEq(Image(3, 2))),
            "equals the expected 3x2 image");
}

TEST(HasPixel, ChecksOnePixel) {
  Image image(2, 2, kRed);
  image.At(1, 1) = kBlue;
  EXPECT_THAT(image, HasPixel(1, 1, kBlue));
  EXPECT_THAT(image, Not(HasPixel(0, 0, kBlue)));
  EXPECT_EQ(Explain(HasPixel(0, 0, kBlue), image), "whose pixel is rgba(255, 0, 0, 255)");
}

TEST(HasPixel, RejectsPixelsOutsideTheImage) {
  EXPECT_THAT(Image(2, 2), Not(HasPixel(2, 0, kRed)));
  EXPECT_EQ(Explain(HasPixel(5, 5, kRed), Image(2, 2)), "which is 2x2, so the pixel is outside");
}

}  // namespace
}  // namespace dsb::testing
