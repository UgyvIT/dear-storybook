#include <filesystem>

#include <gtest/gtest.h>

#include "dsb/base/expected.h"
#include "dsb/base/process.h"

namespace dsb {
namespace {

TEST(CurrentExecutable, NamesThisTestProgram) {
  const Expected<std::filesystem::path> path = CurrentExecutable();
  ASSERT_TRUE(path) << path.error().ToString();
  EXPECT_TRUE(path->is_absolute());
  EXPECT_TRUE(std::filesystem::exists(*path));
  EXPECT_EQ(path->stem(), "dsb_base_tests");
}

}  // namespace
}  // namespace dsb
