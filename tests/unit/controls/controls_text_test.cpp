#include <string>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>

#include "controls_harness.h"
#include "support/sample_components.h"

namespace dsb::controls {
namespace {

using testing::ControlsHarness;

constexpr int kText = 1;
constexpr int kNote = 8;
constexpr int kTooltip = 9;
constexpr int kTooltipOptions = 10;

class TextControlsTest : public ::testing::Test {
 protected:
  void SetUp() override { panel_.Input().Frames(2); }

  void ReplaceText(int tab_stops, std::string_view text) {
    panel_.Input().Tab(tab_stops);
    panel_.Input().Press(dsb::testing::WithCtrl(ImGuiKey_A));
    panel_.Input().Type(text);
  }

  ControlsHarness<sample::BadgeProps> panel_;
};

TEST_F(TextControlsTest, EditsAStringViewThroughTheBuffers) {
  ReplaceText(kText, "Shipped");
  EXPECT_EQ(panel_.Value().text, "Shipped");
  EXPECT_EQ(panel_.Buffers().StringCount(), 1U);
  EXPECT_TRUE(panel_.Input().IsEditingText());
}

TEST_F(TextControlsTest, ReportsEveryEditedFrame) {
  ReplaceText(kText, "A");
  panel_.Input().Type("B");
  EXPECT_EQ(panel_.Value().text, "AB");
  EXPECT_EQ(panel_.ChangedFrames(), 2);
}

TEST_F(TextControlsTest, KeepsLineBreaksInAMultilineField) {
  // A multi-line box scrolls in a child window: Ctrl+A reaches it once a click focuses that.
  panel_.Input().Tab(kNote);
  panel_.Input().Click(panel_.Input().FocusedRect().Centre());
  panel_.Input().Press(dsb::testing::WithCtrl(ImGuiKey_A));
  panel_.Input().Type("one");
  panel_.Input().Press(ImGuiKey_Enter);
  panel_.Input().Type("two");
  EXPECT_EQ(panel_.Value().note, "one\ntwo");
}

TEST_F(TextControlsTest, TakesFreeTextInAFieldWithSuggestions) {
  ReplaceText(kTooltip, "Custom");
  EXPECT_EQ(std::string_view(panel_.Value().tooltip), "Custom");
}

TEST_F(TextControlsTest, FillsInASuggestion) {
  panel_.Input().Tab(kTooltipOptions);
  panel_.Input().Press(ImGuiKey_Space);  // opens on the current text, the first option
  panel_.Input().Frames(2);
  panel_.Input().Press(ImGuiKey_DownArrow);
  panel_.Input().Press(ImGuiKey_Enter);
  EXPECT_EQ(std::string_view(panel_.Value().tooltip), "Waiting");
}

}  // namespace
}  // namespace dsb::controls
