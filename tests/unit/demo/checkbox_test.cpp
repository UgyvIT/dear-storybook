#include "demo/ui/Checkbox.h"

#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;
using testing::Height;
using testing::Width;

// Draws one checkbox and stores toggles back into its props, as a caller does.
class CheckboxTest : public ::testing::Test {
 protected:
  CheckboxTest() : harness_([this] { Draw(); }) {}

  void Draw() {
    const CheckboxResult result = Checkbox("##checkbox", props_);
    if (result.changed) {
      props_.checked = result.checked;
      props_.indeterminate = false;
      ++changes_;
    }
  }

  void Click() {
    harness_.Input().Frames(2);
    harness_.Input().Click(harness_.LastItem().Centre());
  }

  CheckboxProps props_;
  int changes_ = 0;
  ComponentHarness harness_;
};

TEST_F(CheckboxTest, TogglesOnAClick) {
  Click();
  EXPECT_TRUE(props_.checked);
  Click();
  EXPECT_FALSE(props_.checked);
  EXPECT_EQ(changes_, 2);
}

TEST_F(CheckboxTest, ChecksAnIndeterminateBox) {
  props_.indeterminate = true;
  Click();
  EXPECT_TRUE(props_.checked);
  EXPECT_FALSE(props_.indeterminate);
}

TEST_F(CheckboxTest, IgnoresClicksWhenDisabled) {
  props_.disabled = true;
  Click();
  EXPECT_EQ(changes_, 0);
}

TEST_F(CheckboxTest, IsToggledFromTheKeyboard) {
  harness_.Input().Frames(2);
  harness_.Input().Tab();
  harness_.Input().Press(ImGuiKey_Space);
  EXPECT_TRUE(props_.checked);
}

TEST_F(CheckboxTest, TakesTheHeightOfASmallControl) {
  harness_.Input().Frames(1);
  EXPECT_EQ(Height(harness_.LastItem()), CurrentTheme().metrics.ForSize(Size::Small).height);
}

TEST_F(CheckboxTest, GrowsWithItsDescription) {
  harness_.Input().Frames(1);
  const dsb::testing::ItemRect plain = harness_.LastItem();
  props_.description = "At most one email a month, and never on weekends or public holidays.";
  harness_.Input().Frames(1);
  EXPECT_GT(Height(harness_.LastItem()), Height(plain));
  EXPECT_GT(Width(harness_.LastItem()), Width(plain));
}

}  // namespace
}  // namespace demo::ui
