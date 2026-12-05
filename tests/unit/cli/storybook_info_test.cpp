#include "dsb/cli/storybook_info.h"

#include <gtest/gtest.h>

namespace dsb::cli {
namespace {

TEST(StorybookInfo, DefaultsToTheGenericName) {
  // No registrar is linked into the test executable.
  EXPECT_EQ(CurrentStorybookInfo(), StorybookInfo{});
  EXPECT_EQ(CurrentStorybookInfo().name, "dearstorybook");
}

TEST(StorybookInfo, KeepsTheLastRegistration) {
  const StorybookInfo before = CurrentStorybookInfo();
  const StorybookInfoRegistrar first({.name = "first"});
  const StorybookInfoRegistrar second(
      {.name = "demo", .default_config = "/demo/dearstorybook.json"});
  EXPECT_EQ(CurrentStorybookInfo().name, "demo");
  EXPECT_EQ(CurrentStorybookInfo().default_config, "/demo/dearstorybook.json");
  const StorybookInfoRegistrar restore(before);
}

}  // namespace
}  // namespace dsb::cli
