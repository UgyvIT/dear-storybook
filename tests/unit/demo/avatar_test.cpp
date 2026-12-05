#include "demo/ui/Avatar.h"

#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;
using testing::Height;
using testing::Width;

TEST(AvatarInitials, TakesTheFirstAndLastWord) {
  EXPECT_EQ(Initials("Ada Lovelace"), "AL");
  EXPECT_EQ(Initials("  augusta ada   king  "), "AK");
}

TEST(AvatarInitials, TakesOneLetterFromOneWord) {
  EXPECT_EQ(Initials("Plato"), "P");
  EXPECT_EQ(Initials(""), "");
}

TEST(AvatarInitials, KeepsWholeUtf8Characters) {
  EXPECT_EQ(Initials("\xC3\x89mile Zola"), "\xC3\x89Z");  // "Émile Zola"
}

class AvatarTest : public ::testing::Test {
 protected:
  AvatarTest() : harness_([this] { Draw(); }) {}

  void Draw() {
    if (Avatar("##avatar", props_).clicked) {
      ++clicks_;
    }
  }

  AvatarProps props_;
  int clicks_ = 0;
  ComponentHarness harness_;
};

TEST_F(AvatarTest, IsASquareAsTallAsAControlOfItsSize) {
  const Metrics& metrics = CurrentTheme().metrics;
  for (const Size size : {Size::Small, Size::Medium, Size::Large}) {
    props_.size = size;
    harness_.Input().Frames(1);
    EXPECT_EQ(Height(harness_.LastItem()), metrics.ForSize(size).height);
    EXPECT_EQ(Width(harness_.LastItem()), Height(harness_.LastItem()));
  }
}

TEST_F(AvatarTest, ReportsAClick) {
  harness_.Input().Frames(2);
  harness_.Input().Click(harness_.LastItem().Centre());
  EXPECT_EQ(clicks_, 1);
}

}  // namespace
}  // namespace demo::ui
