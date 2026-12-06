#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/core/forced_state.h"

#include "support/scripted_input.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {
namespace {

// The canvas toolbar's "State" pill sits at a fixed place in the 1280 x 800 default layout
// (see workbench_dark.png); its popup lists Hover first.
constexpr ImVec2 kStatePill(760.0F, 80.0F);
constexpr ImVec2 kHoverRow(745.0F, 106.0F);

TEST_F(WorkbenchUiTest, ForcesAStateOntoTheStoryFromTheCanvasToolbar) {
  input_.Frames(3);
  input_.Click(kStatePill);
  input_.Click(kHoverRow);
  input_.Frames(2);
  EXPECT_TRUE(workbench_.State().forced.hover);
  EXPECT_TRUE(workbench_.Story().Params().forced.hover);
}

// Several forced states must not widen the pill until the toolbar drops it: the open popup
// would go with it, and nothing else turns the states off.
TEST_F(WorkbenchUiTest, KeepsTheStatePillAndItsPopupWithSeveralStatesForced) {
  input_.Frames(3);
  input_.Click(kStatePill);
  workbench_.State().forced =
      ForcedState{.hover = true, .pressed = true, .focus = true, .disabled = true};
  input_.Frames(2);
  input_.Click(kHoverRow);  // still open: its first row turns Hover off
  input_.Frames(2);
  EXPECT_FALSE(workbench_.State().forced.hover);
  EXPECT_TRUE(workbench_.State().forced.pressed);
}

// The canvas clears the pixel readout only while it draws: hidden behind Docs, it must not leave
// the last pixel in the status bar.
TEST_F(WorkbenchUiTest, DropsThePixelReadoutWhenTheCanvasIsHidden) {
  input_.Frames(3);
  input_.MoveMouse(ImVec2(610.0F, 435.0F));  // the story, in the middle of the canvas
  input_.Frames(2);
  ASSERT_TRUE(workbench_.State().probe.has_value());
  input_.Press(ImGuiKey_2);  // Docs
  input_.Frames(3);
  EXPECT_FALSE(workbench_.State().probe.has_value());
}

}  // namespace
}  // namespace dsb::app_ui
