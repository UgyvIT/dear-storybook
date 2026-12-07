#include "dsb/image/diff.h"

#include <limits>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "dsb/image/image.h"
#include "dsb/image/ops.h"

#include "support/image_matchers.h"

namespace dsb {
namespace {

using testing::HasPixel;

constexpr Rgba8 kWhite{255, 255, 255, 255};
constexpr Rgba8 kBlack{0, 0, 0, 255};
constexpr Rgba8 kGrey{128, 128, 128, 255};
constexpr Rgba8 kRed{255, 0, 0, 255};
constexpr Rgba8 kYellow{255, 255, 0, 255};

// White 5x5 with black columns 0 and 1: a hard vertical edge.
Image Edge() {
  Image image(5, 5, kWhite);
  Fill(image, {0, 0, 2, 5}, kBlack);
  return image;
}

Image WithPixel(Image image, int x, int y, Rgba8 colour) {
  image.At(x, y) = colour;
  return image;
}

TEST(Compare, TakesTheFastPathForIdenticalImages) {
  const DiffResult result = Compare(Edge(), Edge());
  EXPECT_TRUE(result.identical);
  EXPECT_TRUE(result.passed);
  EXPECT_EQ(result.diff_pixels, 0);
  EXPECT_EQ(result.total_pixels, 25);
  EXPECT_TRUE(result.diff_image.Empty());
}

TEST(Compare, TreatsEmptyImagesAsIdentical) {
  const DiffResult result = Compare(Image(), Image());
  EXPECT_TRUE(result.identical);
  EXPECT_TRUE(result.passed);
  EXPECT_EQ(result.total_pixels, 0);
}

TEST(Compare, CountsAPixelBeyondTheThreshold) {
  const DiffResult result =
      Compare(Image(4, 4, kWhite), WithPixel(Image(4, 4, kWhite), 2, 1, kBlack));
  EXPECT_FALSE(result.identical);
  EXPECT_FALSE(result.passed);
  EXPECT_EQ(result.diff_pixels, 1);
  EXPECT_EQ(result.antialiased_pixels, 0);
  EXPECT_DOUBLE_EQ(result.diff_ratio, 1.0 / 16.0);
  EXPECT_EQ(result.diff_bounds, (Rect{2, 1, 1, 1}));
}

TEST(Compare, MarksDifferencesOverTheFadedBaseline) {
  const Image baseline = WithPixel(Image(3, 1, kWhite), 0, 0, kBlack);
  const DiffResult result = Compare(baseline, WithPixel(baseline, 2, 0, kGrey));
  ASSERT_EQ(result.diff_image.Width(), 3);
  EXPECT_THAT(result.diff_image, HasPixel(0, 0, Rgba8{230, 230, 230, 255}));  // faded black
  EXPECT_THAT(result.diff_image, HasPixel(1, 0, kWhite));
  EXPECT_THAT(result.diff_image, HasPixel(2, 0, kRed));
}

TEST(Compare, BoundsAllDifferences) {
  Image actual(10, 10, kWhite);
  actual.At(2, 7) = kBlack;
  actual.At(6, 3) = kBlack;
  EXPECT_EQ(Compare(Image(10, 10, kWhite), actual).diff_bounds, (Rect{2, 3, 5, 5}));
}

TEST(Compare, IgnoresChangesBelowTheThreshold) {
  const DiffResult result =
      Compare(Image(2, 2, {100, 100, 100, 255}), Image(2, 2, {102, 100, 100, 255}));
  EXPECT_FALSE(result.identical);
  EXPECT_TRUE(result.passed);
  EXPECT_EQ(result.diff_pixels, 0);
  EXPECT_EQ(result.diff_bounds, Rect{});
  EXPECT_FALSE(result.diff_image.Empty());
}

TEST(Compare, CountsEveryChangeAtThresholdZero) {
  const DiffResult result = Compare(Image(2, 2, {100, 100, 100, 255}),
                                    Image(2, 2, {101, 100, 100, 255}), {.threshold = 0.0});
  EXPECT_EQ(result.diff_pixels, 4);
}

TEST(Compare, UsesThePerceptualDistance) {
  // Black against white is a distance of about 32857 out of 35215: different at a threshold
  // of 0.96 (limit 32454), the same at 0.97 (limit 33134).
  EXPECT_EQ(Compare(Image(1, 1, kBlack), Image(1, 1, kWhite), {.threshold = 0.96}).diff_pixels, 1);
  EXPECT_EQ(Compare(Image(1, 1, kBlack), Image(1, 1, kWhite), {.threshold = 0.97}).diff_pixels, 0);
}

TEST(Compare, WeighsBrightnessAboveHue) {
  // Equal steps in blue and green: blue barely changes brightness (distance about 90), green
  // does (about 400). A threshold of 0.08 (limit 225) tells them apart, as the eye does.
  const DiffOptions options{.threshold = 0.08};
  EXPECT_EQ(Compare(Image(1, 1, {0, 0, 0, 255}), Image(1, 1, {0, 0, 40, 255}), options).diff_pixels,
            0);
  EXPECT_EQ(Compare(Image(1, 1, {0, 0, 0, 255}), Image(1, 1, {0, 40, 0, 255}), options).diff_pixels,
            1);
}

TEST(Compare, ClampsTheThreshold) {
  EXPECT_EQ(
      Compare(Image(1, 1, kBlack), Image(1, 1, {1, 0, 0, 255}), {.threshold = -1.0}).diff_pixels,
      1);
  EXPECT_EQ(Compare(Image(1, 1, kBlack), Image(1, 1, kWhite), {.threshold = 5.0}).diff_pixels, 0);
}

TEST(Compare, BlendsTransparentPixelsOverWhite) {
  const DiffResult result =
      Compare(Image(2, 2, Rgba8{0, 0, 0, 0}), Image(2, 2, kWhite), {.threshold = 0.0});
  EXPECT_FALSE(result.identical);
  EXPECT_EQ(result.diff_pixels, 0);
}

TEST(Compare, ReportsAntialiasingOnSharedEdges) {
  const DiffResult result = Compare(Edge(), WithPixel(Edge(), 2, 2, kGrey));
  EXPECT_TRUE(result.passed);
  EXPECT_EQ(result.diff_pixels, 0);
  EXPECT_EQ(result.antialiased_pixels, 1);
  EXPECT_THAT(result.diff_image, HasPixel(2, 2, kYellow));
}

TEST(Compare, DetectsAntialiasingInEitherImage) {
  const DiffResult result = Compare(WithPixel(Edge(), 2, 2, kGrey), Edge());
  EXPECT_EQ(result.antialiased_pixels, 1);
  EXPECT_EQ(result.diff_pixels, 0);
}

TEST(Compare, CountsAntialiasingWhenAskedTo) {
  const DiffResult result =
      Compare(Edge(), WithPixel(Edge(), 2, 2, kGrey), {.ignore_antialiasing = false});
  EXPECT_FALSE(result.passed);
  EXPECT_EQ(result.diff_pixels, 1);
  EXPECT_EQ(result.antialiased_pixels, 0);
}

TEST(Compare, DoesNotMistakeIsolatedSpotsForAntialiasing) {
  const DiffResult result =
      Compare(Image(5, 5, kWhite), WithPixel(Image(5, 5, kWhite), 2, 2, kGrey));
  EXPECT_EQ(result.diff_pixels, 1);
  EXPECT_EQ(result.antialiased_pixels, 0);
}

TEST(Compare, DoesNotMistakeAMovedEdgeForAntialiasing) {
  Image moved(5, 5, kWhite);
  Fill(moved, {0, 0, 3, 5}, kBlack);  // the edge moved one column: a real change
  const DiffResult result = Compare(Edge(), moved);
  EXPECT_EQ(result.diff_pixels, 5);
  EXPECT_EQ(result.antialiased_pixels, 0);
}

TEST(Compare, AllowsAFixedNumberOfPixels) {
  Image actual(10, 10, kWhite);
  actual.At(1, 1) = kBlack;
  actual.At(8, 8) = kBlack;
  EXPECT_TRUE(Compare(Image(10, 10, kWhite), actual, {.max_diff_pixels = 2}).passed);
  EXPECT_FALSE(Compare(Image(10, 10, kWhite), actual, {.max_diff_pixels = 1}).passed);
}

TEST(Compare, AllowsAShareOfPixels) {
  Image actual(10, 10, kWhite);
  Fill(actual, {0, 0, 5, 1}, kBlack);  // 5 of 100 pixels
  EXPECT_TRUE(Compare(Image(10, 10, kWhite), actual, {.max_diff_ratio = 0.05}).passed);
  EXPECT_FALSE(Compare(Image(10, 10, kWhite), actual, {.max_diff_ratio = 0.04}).passed);
}

// 0.29 * 100 is 28.999999999999996 in doubles: rounded down, it would allow only 28 pixels.
TEST(Compare, AllowsEveryPixelTheShareNames) {
  Image actual(10, 10, kWhite);
  Fill(actual, {0, 0, 10, 2}, kBlack);
  Fill(actual, {0, 2, 9, 1}, kBlack);  // 29 of 100 pixels
  EXPECT_TRUE(Compare(Image(10, 10, kWhite), actual, {.max_diff_ratio = 0.29}).passed);
  EXPECT_EQ(AllowedDiffPixels({.max_diff_ratio = 0.29}, 100), 29);
  EXPECT_EQ(AllowedDiffPixels({.max_diff_ratio = 0.57}, 10000), 5700);
  EXPECT_EQ(AllowedDiffPixels({.max_diff_ratio = 0.289}, 100), 28);
}

// A story's own tolerance is not range-checked as the project's is.
TEST(Compare, TakesAnAllowanceOutsideItsRangeAtItsNearestEnd) {
  EXPECT_EQ(AllowedDiffPixels({.max_diff_pixels = -1}, 100), 0);
  EXPECT_EQ(AllowedDiffPixels({.max_diff_ratio = -0.5}, 100), 0);
  EXPECT_EQ(AllowedDiffPixels({.max_diff_ratio = 1e300}, 100), 100);
  EXPECT_EQ(AllowedDiffPixels({.max_diff_ratio = std::numeric_limits<double>::infinity()}, 100),
            100);
  EXPECT_EQ(AllowedDiffPixels({.max_diff_ratio = std::numeric_limits<double>::quiet_NaN()}, 100),
            0);
  // Only anti-aliasing changed: no pixel counts, so no allowance can be too small.
  EXPECT_TRUE(Compare(Edge(), WithPixel(Edge(), 2, 2, kGrey), {.max_diff_pixels = -1}).passed);
}

// Nor is its colour threshold: a NaN one is none, so only identical pixels are the same.
TEST(Compare, TakesANaNThresholdAsNone) {
  const Image white(10, 10, kWhite);
  const DiffResult result = Compare(white, WithPixel(white, 2, 2, kGrey),
                                    {.threshold = std::numeric_limits<double>::quiet_NaN()});
  EXPECT_EQ(result.diff_pixels, 1);
}

TEST(Compare, UsesTheLargerAllowance) {
  Image actual(10, 10, kWhite);
  Fill(actual, {0, 0, 5, 1}, kBlack);
  EXPECT_TRUE(Compare(Image(10, 10, kWhite), actual, {.max_diff_ratio = 0.01, .max_diff_pixels = 5})
                  .passed);
  EXPECT_TRUE(Compare(Image(10, 10, kWhite), actual, {.max_diff_ratio = 0.05, .max_diff_pixels = 1})
                  .passed);
}

TEST(Compare, FailsWhenSizesDiffer) {
  const DiffResult result =
      Compare(Image(4, 4, kWhite), Image(5, 4, kWhite), {.max_diff_pixels = 100});
  EXPECT_TRUE(result.size_mismatch);
  EXPECT_FALSE(result.passed);  // no allowance excuses a size change
  EXPECT_EQ(result.diff_pixels, 4);
  EXPECT_EQ(result.total_pixels, 20);
  EXPECT_EQ(result.diff_bounds, (Rect{4, 0, 1, 4}));
  ASSERT_EQ(result.diff_image.Width(), 5);
  EXPECT_THAT(result.diff_image, HasPixel(4, 3, kRed));
  EXPECT_THAT(result.diff_image, HasPixel(3, 3, kWhite));
}

TEST(Compare, ComparesTheOverlapOfDifferentSizes) {
  const DiffResult result =
      Compare(Image(2, 3, kWhite), WithPixel(Image(3, 2, kWhite), 0, 0, kBlack));
  EXPECT_EQ(result.total_pixels, 9);
  // The 2x2 overlap holds one change; the other 5 pixels of the 3x3 canvas exist in at most one
  // of the images.
  EXPECT_EQ(result.diff_pixels, 6);
  EXPECT_EQ(result.diff_bounds, (Rect{0, 0, 3, 3}));
}

TEST(Compare, TreatsAMissingBaselineAsAllDifferent) {
  const DiffResult result = Compare(Image(), Image(2, 2, kWhite));
  EXPECT_TRUE(result.size_mismatch);
  EXPECT_EQ(result.diff_pixels, 4);
  EXPECT_DOUBLE_EQ(result.diff_ratio, 1.0);
}

}  // namespace
}  // namespace dsb
