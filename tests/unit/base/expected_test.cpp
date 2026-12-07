#include "dsb/base/expected.h"

#include <memory>
#include <string>
#include <utility>

#include <gtest/gtest.h>

namespace dsb {
namespace {

Expected<int> ParsePositive(int input) {
  if (input <= 0) {
    return MakeError(ErrorCode::kInvalidArgument, "must be positive", "/input");
  }
  return input;
}

Expected<void> Validate(bool ok) {
  if (!ok) {
    return MakeError(ErrorCode::kFailedPrecondition, "not ready");
  }
  return {};
}

TEST(Expected, HoldsValueWhenConstructedFromValue) {
  const Expected<int> result = ParsePositive(7);
  ASSERT_TRUE(result.has_value());
  EXPECT_TRUE(static_cast<bool>(result));
  EXPECT_EQ(result.value(), 7);
  EXPECT_EQ(*result, 7);
}

TEST(Expected, HoldsErrorWhenConstructedFromUnexpected) {
  const Expected<int> result = ParsePositive(-1);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error().code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(result.error().message, "must be positive");
  EXPECT_EQ(result.error().context, "/input");
}

TEST(Expected, ValueOrReturnsFallbackOnlyOnError) {
  EXPECT_EQ(ParsePositive(3).value_or(42), 3);
  EXPECT_EQ(ParsePositive(0).value_or(42), 42);
}

TEST(Expected, ArrowOperatorReachesMembers) {
  Expected<std::string> text = std::string("hello");
  EXPECT_EQ(text->size(), 5U);
  text->append("!");
  EXPECT_EQ(*text, "hello!");
}

TEST(Expected, SupportsMoveOnlyValues) {
  Expected<std::unique_ptr<int>> owner = std::make_unique<int>(5);
  ASSERT_TRUE(owner);
  const std::unique_ptr<int> taken = std::move(owner).value();
  ASSERT_NE(taken, nullptr);
  EXPECT_EQ(*taken, 5);
}

TEST(Expected, SupportsCustomErrorTypes) {
  const Expected<int, std::string> failed = Unexpected(std::string("boom"));
  ASSERT_FALSE(failed);
  EXPECT_EQ(failed.error(), "boom");
}

TEST(Expected, ErrorCanBeMovedOut) {
  Expected<int> failed = ParsePositive(0);
  const Error error = std::move(failed).error();
  EXPECT_EQ(error.code, ErrorCode::kInvalidArgument);
}

TEST(ExpectedVoid, DefaultConstructedIsSuccess) {
  const Expected<void> result;
  EXPECT_TRUE(result.has_value());
  result.value();  // must not terminate
}

TEST(ExpectedVoid, CarriesError) {
  const Expected<void> result = Validate(false);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().code, ErrorCode::kFailedPrecondition);
  EXPECT_TRUE(Validate(true));
}

using ExpectedDeathTest = ::testing::Test;

TEST_F(ExpectedDeathTest, ValueOnErrorTerminates) {
  const Expected<int> failed = ParsePositive(0);
  EXPECT_DEATH((void)failed.value(), "value\\(\\) called on an Expected holding an error");
}

TEST_F(ExpectedDeathTest, ErrorOnValueTerminates) {
  const Expected<int> ok = ParsePositive(1);
  EXPECT_DEATH((void)ok.error(), "error\\(\\) called on an Expected holding a value");
}

TEST_F(ExpectedDeathTest, ErrorOnVoidSuccessTerminates) {
  const Expected<void> ok;
  EXPECT_DEATH((void)ok.error(), "successful Expected<void>");
}

}  // namespace
}  // namespace dsb
