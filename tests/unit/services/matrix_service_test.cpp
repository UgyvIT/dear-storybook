#include "matrix_service.h"

#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "dsb/image/image.h"

namespace dsb::services {
namespace {

TEST(CountCellPixels, AddsEachImagesPixelsUpToTheLimit) {
  std::uint64_t covered = 0;
  EXPECT_TRUE(CountCellPixels(covered, Image(4, 3), 24));
  EXPECT_TRUE(CountCellPixels(covered, Image(3, 4), 24));
  EXPECT_EQ(covered, 24U) << "as many as a sheet holds still fit";
}

TEST(CountCellPixels, RefusesTheImageThatGoesPastTheLimit) {
  std::uint64_t covered = 20;
  const Expected<void> fits = CountCellPixels(covered, Image(2, 3), 24);
  ASSERT_FALSE(fits);
  EXPECT_EQ(fits.error().code, ErrorCode::kInvalidArgument);
  EXPECT_NE(fits.error().message.find("fewer modes"), std::string::npos) << fits.error().message;
}

TEST(CountCellPixels, CountsTheEmptyImageOfAFailedCellAsNothing) {
  std::uint64_t covered = 24;
  EXPECT_TRUE(CountCellPixels(covered, Image(), 24));
}

}  // namespace
}  // namespace dsb::services
