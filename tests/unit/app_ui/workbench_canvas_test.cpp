#include <gtest/gtest.h>
#include <imgui.h>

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

}  // namespace
}  // namespace dsb::app_ui
