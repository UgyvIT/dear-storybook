#include "snapshot_check.h"

#include <gtest/gtest.h>

#include "dsb/image/diff.h"
#include "dsb/image/image.h"

namespace dsb::snapshot {
namespace {

TEST(DescribeDiffTest, CountsDifferingPixelsAgainstTheAllowance) {
  const Image image(10, 10);
  DiffResult diff{.diff_pixels = 12, .total_pixels = 100, .diff_ratio = 0.12};
  EXPECT_EQ(DescribeDiff(diff, {}, image, image), "12 pixels differ (12.00% of 100); 0 allowed");
  EXPECT_EQ(DescribeDiff(diff, {.max_diff_ratio = 0.05, .max_diff_pixels = 3}, image, image),
            "12 pixels differ (12.00% of 100); 5 allowed");
  diff = {.diff_pixels = 1, .total_pixels = 100, .diff_ratio = 0.01};
  EXPECT_EQ(DescribeDiff(diff, {.max_diff_pixels = 7}, image, image),
            "1 pixel differs (1.00% of 100); 7 allowed");
}

TEST(DescribeDiffTest, MentionsIgnoredAntiAliasing) {
  const Image image(10, 10);
  const DiffResult diff{
      .diff_pixels = 2, .antialiased_pixels = 5, .total_pixels = 100, .diff_ratio = 0.02};
  EXPECT_EQ(DescribeDiff(diff, {}, image, image),
            "2 pixels differ (2.00% of 100); 0 allowed; 5 anti-aliased ignored");
}

TEST(DescribeDiffTest, ReportsASizeChange) {
  const DiffResult diff{.size_mismatch = true, .diff_pixels = 50, .total_pixels = 60};
  EXPECT_EQ(DescribeDiff(diff, {}, Image(5, 10), Image(6, 10)),
            "The size changed from 5x10 to 6x10");
}

}  // namespace
}  // namespace dsb::snapshot
