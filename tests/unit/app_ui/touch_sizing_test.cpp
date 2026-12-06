#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/app_ui/touch_point.h"

#include "compact_fixture.h"
#include "support/scripted_input.h"
#include "theme/apply_theme.h"
#include "theme/tokens.h"

namespace dsb::app_ui {
namespace {

TEST(TouchTokens, HitTargetsGrowForAFinger) {
  const Tokens mouse{.scale = 2.0F};
  EXPECT_EQ(mouse.Hit(26.0F), 52.0F);
  const Tokens finger{.scale = 2.0F, .touch = true};
  EXPECT_EQ(finger.Hit(26.0F), 2.0F * metrics::kTouchTarget);
  EXPECT_EQ(finger.Hit(56.0F), 112.0F);  // already large enough
  EXPECT_EQ(finger.Px(26.0F), 52.0F);    // drawing sizes stay
}

TEST(TouchTokens, FramesAreAFingerTall) {
  ImGuiStyle style;
  ApplyTheme({.touch = true}, style);
  EXPECT_EQ(style.FontSizeBase + (2.0F * style.FramePadding.y), metrics::kTouchTarget);
  EXPECT_EQ(style.ItemSpacing.y, 8.0F);
  EXPECT_EQ(style.ScrollbarSize, 4.0F);  // an indicator: the finger drags the content
  ApplyTheme({}, style);
  EXPECT_LT(style.FontSizeBase + (2.0F * style.FramePadding.y), metrics::kTouchTarget);
}

TEST(TouchTokens, ScrollbarsKeepAGrabToSee) {
  ImGuiStyle style;
  ApplyTheme({.touch = true}, style);
  // Dear ImGui insets the grab by the padding on both sides.
  EXPECT_GE(style.ScrollbarSize - (2.0F * style.ScrollbarPadding), 2.0F);
}

class TouchSizingTest : public CompactShellTest {
 protected:
  void Tap(ImVec2 at) {
    using Phase = TouchPoint::Phase;
    workbench_.Touch({.phase = Phase::kDown, .finger = 1, .x = at.x, .y = at.y, .time = time_});
    input_.Frames(1);
    workbench_.Touch(
        {.phase = Phase::kUp, .finger = 1, .x = at.x, .y = at.y, .time = time_ + 0.05});
    input_.Frames(6);
    time_ += 1.0;
  }

  void MoveMouse(ImVec2 at) {
    ImGui::GetIO().AddMouseSourceEvent(ImGuiMouseSource_Mouse);
    input_.MoveMouse(at);
  }

  // The height of the story list's rows together.
  static float TreeHeight() {
    for (const ImGuiWindow* window : ImGui::GetCurrentContext()->Windows) {
      if (std::string_view(window->Name).starts_with("##compact-sidebar/tree_")) {
        return window->ContentSize.y;
      }
    }
    return 0.0F;
  }

  double time_ = 1.0;
};

TEST_F(TouchSizingTest, AFingersTapLandsBeforeTheWorkbenchGrows) {
  input_.Frames(3);
  EXPECT_FALSE(workbench_.State().touch);
  EXPECT_LT(TopBar().button, metrics::kTouchTarget);
  Tap(BarItem(2));
  EXPECT_EQ(workbench_.State().compact_view, "controls");  // where the finger aimed
  EXPECT_TRUE(workbench_.State().touch);
  input_.Frames(2);
  EXPECT_EQ(TopBar().button, metrics::kTouchTarget);
}

TEST_F(TouchSizingTest, AMouseTakesOverASecondAfterTheLastFinger) {
  input_.Frames(3);
  Tap(BarItem(2));
  ASSERT_TRUE(workbench_.State().touch);
  MoveMouse(ImVec2(100.0F, 300.0F));  // as a browser does right after a tap
  EXPECT_TRUE(workbench_.State().touch);
  input_.Frames(60);
  MoveMouse(ImVec2(120.0F, 300.0F));
  EXPECT_FALSE(workbench_.State().touch);
}

TEST_F(TouchSizingTest, StoryRowsAreAFingerTall) {
  workbench_.State().compact_view = "sidebar";
  input_.Frames(3);
  const float rows = TreeHeight() / metrics::kTreeRowHeight;
  ASSERT_GT(rows, 3.0F);
  workbench_.State().touch = true;
  input_.Frames(3);
  EXPECT_FLOAT_EQ(TreeHeight(), rows * metrics::kTouchTarget);
}

TEST_F(TouchSizingTest, AFingerScrollsASheetTallerThanItsRoom) {
  workbench_.State().touch = true;
  input_.Frames(3);
  input_.Click(TopBarButton(0));  // the mode sheet
  input_.Frames(3);
  const ImGuiWindow* sheet = ImGui::FindWindowByName("##mode-sheet");
  ASSERT_NE(sheet, nullptr);
  ASSERT_GT(sheet->ScrollMax.y, 0.0F);
  using Phase = TouchPoint::Phase;
  const float x = 200.0F;
  const float from = sheet->Pos.y + (sheet->Size.y * 0.8F);
  workbench_.Touch({.phase = Phase::kDown, .finger = 1, .x = x, .y = from, .time = 1.0});
  input_.Frames(2);
  for (int step = 1; step <= 10; ++step) {
    const float y = from - (20.0F * static_cast<float>(step));
    workbench_.Touch(
        {.phase = Phase::kMove, .finger = 1, .x = x, .y = y, .time = 1.0 + (0.05 * step)});
    input_.Frames(1);
  }
  EXPECT_GT(sheet->Scroll.y, 0.0F);
  EXPECT_TRUE(Shown("##mode-sheet"));
}

}  // namespace
}  // namespace dsb::app_ui
