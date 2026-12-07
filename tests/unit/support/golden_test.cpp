#include "support/golden.h"

#include <filesystem>
#include <string>

#include <gtest/gtest.h>

namespace dsb::testing {
namespace {

class GoldenTest : public ::testing::Test {
 protected:
  void SetUp() override {
    if (UpdatingGoldens()) {
      GTEST_SKIP() << "would rewrite the fixture golden file";
    }
  }
};

TEST_F(GoldenTest, AcceptsIdenticalText) {
  EXPECT_TRUE(MatchesGolden("support/sample.txt", "alpha\nbeta\n"));
}

TEST_F(GoldenTest, ShowsTheFirstDifferentLine) {
  const ::testing::AssertionResult result = MatchesGolden("support/sample.txt", "alpha\ngamma\n");
  ASSERT_FALSE(result);
  const std::string message = result.message();
  EXPECT_NE(message.find("first difference at line 2"), std::string::npos) << message;
  EXPECT_NE(message.find("expected: beta"), std::string::npos) << message;
  EXPECT_NE(message.find("actual:   gamma"), std::string::npos) << message;
  EXPECT_NE(message.find("DSB_UPDATE_GOLDEN=1"), std::string::npos) << message;
}

TEST_F(GoldenTest, ReportsMissingTrailingLines) {
  const ::testing::AssertionResult result = MatchesGolden("support/sample.txt", "alpha\n");
  ASSERT_FALSE(result);
  EXPECT_NE(std::string(result.message()).find("<end of file>"), std::string::npos);
}

TEST_F(GoldenTest, ExplainsHowToCreateAMissingGolden) {
  const ::testing::AssertionResult result = MatchesGolden("support/missing.txt", "x");
  ASSERT_FALSE(result);
  EXPECT_NE(std::string(result.message()).find("Golden file missing"), std::string::npos);
}

TEST(GoldenDirectory, PointsAtTheSourceTree) {
  EXPECT_TRUE(std::filesystem::is_directory(GoldenDirectory()));
  EXPECT_EQ(GoldenDirectory().filename(), "golden");
}

}  // namespace
}  // namespace dsb::testing
