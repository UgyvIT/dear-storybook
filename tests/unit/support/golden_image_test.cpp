#include "support/golden_image.h"

#include <filesystem>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "support/golden.h"

namespace dsb::testing {
namespace {

// The image stored in tests/golden/support/sample.png.
Image Sample() {
  Image image(3, 2);
  image.At(0, 0) = {255, 0, 0, 255};
  image.At(1, 0) = {0, 255, 0, 255};
  image.At(2, 0) = {0, 0, 255, 255};
  image.At(0, 1) = {255, 255, 255, 255};
  image.At(1, 1) = {0, 0, 0, 255};
  image.At(2, 1) = {0, 0, 0, 0};
  return image;
}

bool Contains(const ::testing::AssertionResult& result, std::string_view text) {
  return std::string(result.message()).find(text) != std::string::npos;
}

class GoldenImageTest : public ::testing::Test {
 protected:
  void SetUp() override {
    if (UpdatingGoldens()) {
      GTEST_SKIP() << "would rewrite the fixture golden image";
    }
  }
};

TEST_F(GoldenImageTest, AcceptsIdenticalImages) {
  EXPECT_TRUE(MatchesGoldenImage("support/sample.png", Sample()));
}

TEST_F(GoldenImageTest, RejectsASinglePixelChange) {
  Image changed = Sample();
  changed.At(2, 1) = {0, 0, 0, 1};  // invisible, but rendering is exact
  const ::testing::AssertionResult result = MatchesGoldenImage("support/sample.png", changed);
  ASSERT_FALSE(result);
  EXPECT_TRUE(Contains(result, "1 of 6 pixels differ, within x 2..2, y 1..1")) << result.message();
  EXPECT_TRUE(Contains(result, "sample.actual.png")) << result.message();
  EXPECT_TRUE(std::filesystem::exists(GoldenActualDirectory() / "support/sample.actual.png"));
  EXPECT_TRUE(std::filesystem::exists(GoldenActualDirectory() / "support/sample.diff.png"));
}

TEST_F(GoldenImageTest, ReportsSizeChanges) {
  const ::testing::AssertionResult result = MatchesGoldenImage("support/sample.png", Image(4, 2));
  ASSERT_FALSE(result);
  EXPECT_TRUE(Contains(result, "size 4x2 instead of 3x2")) << result.message();
}

TEST_F(GoldenImageTest, ExplainsHowToCreateAMissingGolden) {
  const ::testing::AssertionResult result = MatchesGoldenImage("support/missing.png", Sample());
  ASSERT_FALSE(result);
  EXPECT_TRUE(Contains(result, "Golden image missing")) << result.message();
  EXPECT_TRUE(Contains(result, "DSB_UPDATE_GOLDEN=1")) << result.message();
  EXPECT_TRUE(std::filesystem::exists(GoldenActualDirectory() / "support/missing.actual.png"));
}

}  // namespace
}  // namespace dsb::testing
