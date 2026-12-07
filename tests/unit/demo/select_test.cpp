#include "demo/ui/Select.h"

#include <cmath>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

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

// The open list's window, from Dear ImGui's stack of open popups.
ImRect OpenList() {
  const ImGuiContext& context = *ImGui::GetCurrentContext();
  return context.OpenPopupStack.empty() || context.OpenPopupStack.back().Window == nullptr
             ? ImRect()
             : context.OpenPopupStack.back().Window->Rect();
}

// A select near the bottom of the screen opens its list above the field, where it fits.
TEST(SelectPlacement, OpensItsListAboveAFieldNearTheBottom) {
  const SelectProps props{.label = {}};
  ComponentHarness harness([&] {
    ImGui::Dummy(ImVec2(0.0F, 150.0F));
    static_cast<void>(Select("##select", props));
  });
  harness.Input().Frames(2);
  const dsb::testing::ItemRect field = harness.LastItem();
  harness.Input().Click(field.Centre());
  harness.Input().Frames(2);
  const ImRect list = OpenList();
  ASSERT_GT(list.GetHeight(), 0.0F) << "the list did not open";
  EXPECT_LE(list.Max.y, ImGui::GetIO().DisplaySize.y);
  EXPECT_LE(list.Max.y, field.min.y);
}

// Where the list fits on neither side, it keeps to the roomier one and scrolls.
TEST(SelectPlacement, KeepsAListThatFitsNowhereOnTheScreen) {
  const SelectProps props{.label = {}};
  ComponentHarness harness(
      [&] {
        ImGui::Dummy(ImVec2(0.0F, 30.0F));
        static_cast<void>(Select("##select", props));
      },
      {}, {.width = 400.0F, .height = 120.0F});
  harness.Input().Frames(2);
  const dsb::testing::ItemRect field = harness.LastItem();
  harness.Input().Click(field.Centre());
  harness.Input().Frames(2);
  const ImRect list = OpenList();
  ASSERT_GT(list.GetHeight(), 0.0F) << "the list did not open";
  EXPECT_GE(list.Min.y, field.max.y);
  EXPECT_LE(list.Max.y, ImGui::GetIO().DisplaySize.y);
}

TEST_F(SelectTest, StaysClosedWhenDisabled) {
  props_.disabled = true;
  Open();
  EXPECT_FALSE(open_);
}

// Disabled while its list is open, as a form is while it submits: the list closes unchosen.
TEST_F(SelectTest, TakesNoChoiceOnceDisabledWithItsListOpen) {
  Open();
  ASSERT_TRUE(open_);
  props_.disabled = true;
  harness_.Input().Click(OptionCentre(3));
  harness_.Input().Frames(1);
  EXPECT_EQ(changes_, 0);
  EXPECT_FALSE(open_);
}

}  // namespace
}  // namespace demo::ui
