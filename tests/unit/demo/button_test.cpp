#include "demo/ui/Button.h"

#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;
using testing::Height;
using testing::Width;

// Draws one button with `props` and counts its clicks.
class ButtonTest : public ::testing::Test {
 protected:
  explicit ButtonTest(const ThemeOptions& options = {}) : harness_([this] { Draw(); }, options) {}

  void Draw() {
    if (Button("##button", props_).clicked) {
      ++clicks_;
    }
  }

  void Click() {
    harness_.Input().Frames(2);
    harness_.Input().Click(harness_.LastItem().Centre());
  }

  ButtonProps props_;
  int clicks_ = 0;
  ComponentHarness harness_;
};

TEST_F(ButtonTest, ReportsAClick) {
  Click();
  EXPECT_EQ(clicks_, 1);
}

TEST_F(ButtonTest, IgnoresClicksWhenDisabled) {
  props_.disabled = true;
  Click();
  EXPECT_EQ(clicks_, 0);
}

TEST_F(ButtonTest, IgnoresClicksWhileLoading) {
  props_.loading = true;
  Click();
  EXPECT_EQ(clicks_, 0);
}

TEST_F(ButtonTest, IsActivatedFromTheKeyboard) {
  harness_.Input().Frames(2);
  harness_.Input().Tab();
  const dsb::testing::ItemRect focused = harness_.Input().FocusedRect();
  EXPECT_EQ(focused.min.x, harness_.LastItem().min.x);
  harness_.Input().Press(ImGuiKey_Space);
  EXPECT_EQ(clicks_, 1);
}

TEST_F(ButtonTest, TakesTheHeightOfItsSize) {
  const Metrics& metrics = CurrentTheme().metrics;
  for (const Size size : {Size::Small, Size::Medium, Size::Large}) {
    props_.size = size;
    harness_.Input().Frames(1);
    EXPECT_EQ(Height(harness_.LastItem()), metrics.ForSize(size).height);
  }
}

TEST_F(ButtonTest, GrowsWithItsLabel) {
  props_.label = "Save";
  harness_.Input().Frames(1);
  const float short_width = Width(harness_.LastItem());
  props_.label = "Save and publish";
  harness_.Input().Frames(1);
  EXPECT_GT(Width(harness_.LastItem()), short_width);
}

TEST_F(ButtonTest, IsSquareWithoutALabel) {
  props_.label = {};
  props_.icon = "+";
  harness_.Input().Frames(1);
  EXPECT_EQ(Width(harness_.LastItem()), Height(harness_.LastItem()));
}

TEST_F(ButtonTest, FillsTheAvailableWidthWhenAsked) {
  harness_.Input().Frames(1);
  const float natural = Width(harness_.LastItem());
  props_.fullWidth = true;
  harness_.Input().Frames(1);
  const float full = Width(harness_.LastItem());
  EXPECT_GT(full, natural);
  // A label that does not fit is shortened; the button does not grow past the window.
  props_.label = "A label far longer than the window is wide, so that it ends in an ellipsis";
  harness_.Input().Frames(1);
  EXPECT_EQ(Width(harness_.LastItem()), full);
}

class ScaledButtonTest : public ButtonTest {
 protected:
  ScaledButtonTest() : ButtonTest({.scale = 2.0F}) {}
};

TEST_F(ScaledButtonTest, ScalesWithTheTheme) {
  harness_.Input().Frames(1);
  EXPECT_EQ(Height(harness_.LastItem()), 64.0F);
}

}  // namespace
}  // namespace demo::ui
