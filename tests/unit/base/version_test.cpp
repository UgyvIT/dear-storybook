#include "dsb/version.h"

#include <string>

#include <gtest/gtest.h>

namespace dsb {
namespace {

TEST(Version, StringIsComposedOfTheNumericComponents) {
  const std::string expected = std::to_string(kVersionMajor) + "." + std::to_string(kVersionMinor)
                               + "." + std::to_string(kVersionPatch);
  EXPECT_EQ(kVersion, expected);
}

TEST(Version, ComponentsAreNonNegative) {
  EXPECT_GE(kVersionMajor, 0);
  EXPECT_GE(kVersionMinor, 0);
  EXPECT_GE(kVersionPatch, 0);
}

}  // namespace
}  // namespace dsb
