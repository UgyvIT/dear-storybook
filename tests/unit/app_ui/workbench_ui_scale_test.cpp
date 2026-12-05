// The interface size: the user's percentage on top of the display's content scale.

#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "support/golden_image.h"
#include "support/scripted_input.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {
namespace {

TEST_F(WorkbenchUiTest, CtrlShiftPlusAndMinusChangeTheInterfaceSize) {
  input_.Frames(3);
  input_.Press(dsb::testing::WithCtrlShift(ImGuiKey_Equal));
  input_.Frames(1);
  EXPECT_EQ(workbench_.State().ui_scale_percent, 110);
  EXPECT_FLOAT_EQ(workbench_.App().tokens->scale, 1.1F);
  EXPECT_FLOAT_EQ(ImGui::GetStyle().FontScaleDpi, 1.1F);
  input_.Press(dsb::testing::WithCtrlShift(ImGuiKey_Minus));
  input_.Press(dsb::testing::WithCtrlShift(ImGuiKey_Minus));
  input_.Frames(1);
  EXPECT_EQ(workbench_.State().ui_scale_percent, 90);
  input_.Press(dsb::testing::WithCtrlShift(ImGuiKey_0));
  input_.Frames(1);
  EXPECT_EQ(workbench_.State().ui_scale_percent, 100);
  EXPECT_FLOAT_EQ(workbench_.App().tokens->scale, 1.0F);
}

TEST_F(WorkbenchUiTest, TheCanvasZoomKeysLeaveTheInterfaceAlone) {
  input_.Frames(3);
  input_.Press(dsb::testing::WithCtrl(ImGuiKey_Equal));
  input_.Frames(1);
  EXPECT_EQ(workbench_.State().ui_scale_percent, 100);
  EXPECT_FALSE(workbench_.State().canvas.fit);
}

TEST_F(WorkbenchUiTest, DrawsTheWholeInterfaceLargerAt125Percent) {
  workbench_.State().selected_story_id = "display-status-badge--warning";
  workbench_.State().ui_scale_percent = 125;
  input_.Frames(4);
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage("app_ui/workbench_dark_125.png", ui_.Render()));
}

}  // namespace
}  // namespace dsb::app_ui
