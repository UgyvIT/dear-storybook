#include "support/expected_error.h"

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

}  // namespace
}  // namespace dsb::testing
