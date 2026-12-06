#include <gtest/gtest.h>
#include <imgui.h>

#include "compact_fixture.h"
#include "support/scripted_input.h"
#include "workbench_fixture.h"
#include "workbench_ui.h"

// When the workbench wants every frame (WorkbenchUi::WantsContinuousFrames) and when it waits for
// input instead.

namespace dsb::app_ui {
namespace {

// Frames drawn while the workbench still wants every frame, up to `limit`.
int FramesWhileContinuous(const WorkbenchUi& workbench, dsb::testing::ScriptedInput& input,
                          int limit) {
  int frames = 0;
  while (workbench.WantsContinuousFrames() && frames < limit) {
    input.Frames(1);
    ++frames;
  }
  return frames;
}

TEST_F(WorkbenchUiTest, AStoryBehindAnotherTabWaitsForInput) {
  input_.Frames(3);
  ASSERT_TRUE(workbench_.WantsContinuousFrames());
  input_.Press(ImGuiKey_3);  // the Code tab in front of the canvas
  input_.Frames(2);
  EXPECT_FALSE(workbench_.WantsContinuousFrames());
  input_.Press(ImGuiKey_1);
  input_.Frames(2);
  EXPECT_TRUE(workbench_.WantsContinuousFrames());
}

TEST_F(WorkbenchUiTest, TheDocsTabWantsFramesOnlyUntilItsThumbnailsAreDrawn) {
  input_.Frames(3);
  input_.Press(ImGuiKey_2);
  constexpr int kLimit = 30;
  const int busy = FramesWhileContinuous(workbench_, input_, kLimit);
  EXPECT_GT(busy, 0);  // the gallery's pictures render one a frame
  EXPECT_LT(busy, kLimit);
}

TEST_F(CompactShellTest, OnlyTheCanvasViewKeepsTheStoryAnimating) {
  input_.Frames(3);
  EXPECT_TRUE(workbench_.WantsContinuousFrames());
  input_.Click(BarItem(0));
  input_.Frames(2);
  EXPECT_FALSE(workbench_.WantsContinuousFrames());  // the story list: frames come with input
  input_.Click(BarItem(1));
  input_.Frames(2);
  EXPECT_TRUE(workbench_.WantsContinuousFrames());
}

}  // namespace
}  // namespace dsb::app_ui
