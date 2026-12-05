#include "dsb/base/error.h"

#include <gtest/gtest.h>

namespace dsb {
namespace {

TEST(Error, ToStringIncludesCodeAndMessage) {
  const Error error{ErrorCode::kNotFound, "Unknown story 'x'", ""};
  EXPECT_EQ(error.ToString(), "not_found: Unknown story 'x'");
}

TEST(Error, ToStringAppendsContextWhenPresent) {
  const Error error{ErrorCode::kParse, "Expected a number", "/args/maxWidth"};
  EXPECT_EQ(error.ToString(), "parse_error: Expected a number (at /args/maxWidth)");
}

TEST(Error, EveryCodeHasAStableName) {
  EXPECT_EQ(ErrorCodeName(ErrorCode::kInvalidArgument), "invalid_argument");
  EXPECT_EQ(ErrorCodeName(ErrorCode::kNotFound), "not_found");
  EXPECT_EQ(ErrorCodeName(ErrorCode::kParse), "parse_error");
  EXPECT_EQ(ErrorCodeName(ErrorCode::kIo), "io_error");
  EXPECT_EQ(ErrorCodeName(ErrorCode::kUnsupported), "unsupported");
  EXPECT_EQ(ErrorCodeName(ErrorCode::kFailedPrecondition), "failed_precondition");
  EXPECT_EQ(ErrorCodeName(ErrorCode::kInternal), "internal");
  EXPECT_EQ(ErrorCodeName(ErrorCode::kTimeout), "timeout");
}

TEST(Error, ComparesByValue) {
  const Error a{ErrorCode::kIo, "disk full", "/tmp/x"};
  Error b = a;
  EXPECT_EQ(a, b);
  b.context = "/tmp/y";
  EXPECT_NE(a, b);
}

}  // namespace
}  // namespace dsb
