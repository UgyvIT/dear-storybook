#include "support/expected_access.h"

#include <memory>
#include <stdexcept>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <gtest/gtest-spi.h>

#include "dsb/base/expected.h"

namespace dsb::testing {
namespace {

TEST(ErrorOf, GivesTheErrorOfAFailure) {
  const Expected<int> failed = Unexpected(Error{.code = ErrorCode::kNotFound, .message = "gone"});
  EXPECT_EQ(ErrorOf(failed).code, ErrorCode::kNotFound);
  EXPECT_EQ(ErrorOf(failed).message, "gone");
}

TEST(ErrorOf, FailsTheTestOnAValueInsteadOfEndingIt) {
  EXPECT_NONFATAL_FAILURE(static_cast<void>(ErrorOf(Expected<int>(3))),
                          "expected an error, got a value");
}

TEST(ValueOf, GivesTheValueOfASuccess) {
  EXPECT_EQ(ValueOf(Expected<int>(3)), 3);
  EXPECT_EQ(*ValueOf(Expected<std::unique_ptr<int>>(std::make_unique<int>(4))), 4);
}

TEST(ValueOf, ThrowsTheErrorOfAFailureInsteadOfEndingTheTest) {
  const auto failed = [] {
    return ValueOf(
        Expected<int>(Unexpected(Error{.code = ErrorCode::kNotFound, .message = "gone"})));
  };
  EXPECT_THAT(failed, ::testing::ThrowsMessage<std::runtime_error>(::testing::HasSubstr("gone")));
}

}  // namespace
}  // namespace dsb::testing
