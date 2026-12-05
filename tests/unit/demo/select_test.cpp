#include "demo/ui/Select.h"

#include <cmath>

#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;

// Draws one select without a label and stores a new choice back into its props.
class SelectTest : public ::testing::Test {
 protected:
  SelectTest() : harness_([this] { Draw(); }) { props_.label = {}; }

  void Draw() {
    const SelectResult result = Select("##select", props_);
    open_ = result.open;
    if (result.changed) {
      props_.selected = result.selected;
      ++changes_;
    }
  }

  void Open() {
    harness_.Input().Frames(2);
    field_ = harness_.LastItem();
    harness_.Input().Click(field_.Centre());
    harness_.Input().Frames(1);
  }

  // The centre of an option row in the open list, which starts under the field.
  [[nodiscard]] ImVec2 OptionCentre(int index) const {
    const Metrics& m = CurrentTheme().metrics;
    const float row = m.ForSize(Size::Small).height;
    const float top = field_.max.y + m.field.helperGap + std::round(m.spacing * 0.5F);
    return {field_.min.x + 20.0F, top + ((static_cast<float>(index) + 0.5F) * row)};
  }

  SelectProps props_;
  bool open_ = false;
  int changes_ = 0;
  dsb::testing::ItemRect field_{};
  ComponentHarness harness_;
};

TEST_F(SelectTest, OpensItsListOnAClick) {
  Open();
  EXPECT_TRUE(open_);
}

TEST_F(SelectTest, ChoosesTheClickedOptionAndCloses) {
  Open();
  harness_.Input().Click(OptionCentre(3));
  harness_.Input().Frames(1);
  EXPECT_EQ(props_.selected, 3);
  EXPECT_EQ(changes_, 1);
  EXPECT_FALSE(open_);
}

TEST_F(SelectTest, StaysClosedWhenDisabled) {
  props_.disabled = true;
  Open();
  EXPECT_FALSE(open_);
}

}  // namespace
}  // namespace demo::ui
