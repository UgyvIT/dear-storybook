#include "demo/ui/Switch.h"

#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;
using testing::Width;

// Draws one switch and stores flips back into its props, as a caller does.
class SwitchTest : public ::testing::Test {
 protected:
  SwitchTest() : harness_([this] { Draw(); }) {}

  void Draw() {
    const SwitchResult result = Switch("##switch", props_);
    if (result.changed) {
      props_.on = result.on;
      ++changes_;
    }
  }

  void Click() {
    harness_.Input().Frames(2);
    harness_.Input().Click(harness_.LastItem().Centre());
  }

  SwitchProps props_;
  int changes_ = 0;
  ComponentHarness harness_;
};

TEST_F(SwitchTest, FlipsOnAClick) {
  Click();
  EXPECT_TRUE(props_.on);
  Click();
  EXPECT_FALSE(props_.on);
  EXPECT_EQ(changes_, 2);
}

TEST_F(SwitchTest, IgnoresClicksWhenDisabled) {
  props_.disabled = true;
  Click();
  EXPECT_FALSE(props_.on);
  EXPECT_EQ(changes_, 0);
}

TEST_F(SwitchTest, IsFlippedFromTheKeyboard) {
  harness_.Input().Frames(2);
  harness_.Input().Tab();
  harness_.Input().Press(ImGuiKey_Space);
  EXPECT_TRUE(props_.on);
}

TEST_F(SwitchTest, GrowsWithItsSize) {
  props_.label = {};
  const Metrics& metrics = CurrentTheme().metrics;
  for (const Size size : {Size::Small, Size::Medium, Size::Large}) {
    props_.size = size;
    harness_.Input().Frames(1);
    EXPECT_EQ(Width(harness_.LastItem()), metrics.toggle.ForSize(size).width);
  }
}

}  // namespace
}  // namespace demo::ui
