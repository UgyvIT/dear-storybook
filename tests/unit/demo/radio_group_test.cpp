#include <array>
#include <cmath>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/RadioGroup.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;
using testing::Height;
using testing::Width;

constexpr std::array<std::string_view, 3> kOptions{"Day", "Week", "Month"};

// Draws one group without a label and stores a new choice back into its props.
class RadioGroupTest : public ::testing::Test {
 protected:
  RadioGroupTest() : harness_([this] { Draw(); }) {
    props_.label = {};
    props_.options = kOptions;
  }

  void Draw() {
    const RadioGroupResult result = RadioGroup("##range", props_);
    if (result.changed) {
      props_.selected = result.selected;
      ++changes_;
    }
  }

  // The centre of an option's row, from the group's rectangle: the rows are equally tall and
  // separated by the same gap.
  [[nodiscard]] ImVec2 OptionCentre(int index) const {
    const dsb::testing::ItemRect group = harness_.LastItem();
    const float gap = std::round(CurrentTheme().metrics.spacing * 0.5F);
    const float row = (Height(group) - (2.0F * gap)) / 3.0F;
    return {group.min.x + 4.0F,
            group.min.y + (static_cast<float>(index) * (row + gap)) + (row * 0.5F)};
  }

  void ClickOption(int index) {
    harness_.Input().Frames(2);
    harness_.Input().Click(OptionCentre(index));
  }

  RadioGroupProps props_;
  int changes_ = 0;
  ComponentHarness harness_;
};

TEST_F(RadioGroupTest, ChoosesTheClickedOption) {
  ClickOption(2);
  EXPECT_EQ(props_.selected, 2);
  EXPECT_EQ(changes_, 1);
}

TEST_F(RadioGroupTest, ReportsNoChangeForTheChosenOption) {
  ClickOption(0);
  EXPECT_EQ(props_.selected, 0);
  EXPECT_EQ(changes_, 0);
}

TEST_F(RadioGroupTest, IgnoresClicksWhenDisabled) {
  props_.disabled = true;
  ClickOption(1);
  EXPECT_EQ(props_.selected, 0);
}

TEST_F(RadioGroupTest, LaysOptionsOutSideBySideWhenHorizontal) {
  harness_.Input().Frames(1);
  const dsb::testing::ItemRect vertical = harness_.LastItem();
  props_.horizontal = true;
  harness_.Input().Frames(1);
  EXPECT_LT(Height(harness_.LastItem()), Height(vertical));
  EXPECT_GT(Width(harness_.LastItem()), Width(vertical));
}

}  // namespace
}  // namespace demo::ui
