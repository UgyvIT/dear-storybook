#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "layout_class.h"
#include "support/found.h"
#include "support/scripted_input.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {
namespace {

constexpr int kNarrowestDesktop = static_cast<int>(kCompactWidth);
constexpr float kGroupGap = 20.0F;  // between the toolbar's groups, at scale 1

// Whether the window was drawn in the last frame.
bool Shown(const char* window) {
  const ImGuiWindow* found = ImGui::FindWindowByName(window);
  return found != nullptr && found->WasActive;
}

// The workbench as narrow as the desktop layout gets, with a program name beside the brand.
class WorkbenchToolbarTest : public WorkbenchUiTest {
 protected:
  explicit WorkbenchToolbarTest(const char* program = "demo_storybook")
      : WorkbenchUiTest({.program = program, .deterministic = true}, kNarrowestDesktop, 600) {}

  // The centre of the toolbar's button `from_right` at its right end: 0 is the workbench's
  // theme switch, 1 the command palette's icon.
  [[nodiscard]] static ImVec2 RightButton(int from_right) {
    const ImGuiWindow* bar = ImGui::FindWindowByName("##toolbar");
    const float button = bar->Size.y - (2.0F * bar->WindowPadding.y);
    const float right = bar->Pos.x + bar->Size.x - bar->WindowPadding.x;
    return {right - (button * 0.5F) - (static_cast<float>(from_right) * (button + kGroupGap)),
            bar->Pos.y + (bar->Size.y * 0.5F)};
  }
};

TEST_F(WorkbenchToolbarTest, TheModePillsLeaveTheThemeSwitchFree) {
  input_.Frames(3);
  ASSERT_EQ(workbench_.State().layout, LayoutClass::kDesktop);
  input_.Click(RightButton(0));
  input_.Frames(1);
  EXPECT_EQ(workbench_.State().chrome_theme, ChromeTheme::kLight);
}

TEST_F(WorkbenchToolbarTest, TheModePillsLeaveThePaletteFree) {
  input_.Frames(3);
  input_.Click(RightButton(1));
  input_.Frames(2);
  EXPECT_TRUE(Shown("##command-palette"));
}

// A program name long enough that the left side fits only with the pills unlabelled and the
// name gone: the narrowest toolbar there is.
class LongProgramToolbarTest : public WorkbenchToolbarTest {
 protected:
  LongProgramToolbarTest() : WorkbenchToolbarTest("an_unusually_long_storybook_program_name") {}
};

TEST_F(LongProgramToolbarTest, TheUnlabelledPillsLeaveTheButtonsFree) {
  input_.Frames(3);
  ASSERT_EQ(workbench_.State().layout, LayoutClass::kDesktop);
  input_.Click(RightButton(1));
  input_.Frames(2);
  EXPECT_TRUE(Shown("##command-palette"));
  input_.Press(ImGuiKey_Escape);
  input_.Frames(2);
  input_.Click(RightButton(0));
  input_.Frames(1);
  EXPECT_EQ(workbench_.State().chrome_theme, ChromeTheme::kLight);
}

// A tablet: the desktop layout, sized for a finger.
class TabletToolbarTest : public WorkbenchUiTest {
 protected:
  TabletToolbarTest() : WorkbenchUiTest({.deterministic = true}, 1024, 768) {
    workbench_.State().touch = true;
  }
};

// The pills, sized for a finger, were taller than the toolbar: it cut their tops and bottoms.
TEST_F(TabletToolbarTest, HoldsItsPillsInsideIt) {
  input_.Frames(3);
  ASSERT_EQ(workbench_.State().layout, LayoutClass::kDesktop);
  const ImGuiWindow& bar =
      dsb::testing::Found(ImGui::FindWindowByName("##toolbar"), "##toolbar window");
  input_.Click(ImVec2(bar.Pos.x + 2.0F, bar.Pos.y + (bar.Size.y * 0.5F)));
  input_.Tab();  // to the first pill
  const dsb::testing::ItemRect pill = input_.FocusedRect();
  EXPECT_GE(pill.min.y, bar.Pos.y);
  EXPECT_LE(pill.max.y, bar.Pos.y + bar.Size.y);
}

// The default 1280 x 800 workbench, whose toolbar has room for every pill with its label, the
// interface size and the palette's search field (see workbench_dark.png).
class WideToolbarTest : public WorkbenchUiTest {};

constexpr ImVec2 kDensityPill(452.0F, 20.0F);
constexpr ImVec2 kUiScalePill(973.0F, 20.0F);
constexpr ImVec2 kSearchField(1100.0F, 20.0F);

// A pill's list, as a keyboard picks from it: Down from the current value, then Enter.
TEST_F(WideToolbarTest, APillPicksAModeValueForTheStory) {
  input_.Frames(3);
  input_.Click(kDensityPill);
  input_.Press(ImGuiKey_DownArrow);  // from normal
  input_.Press(ImGuiKey_Enter);
  input_.Frames(2);
  EXPECT_EQ(workbench_.State().mode.density, "spacious");
  ASSERT_NE(workbench_.Story().Session(), nullptr);
  EXPECT_EQ(workbench_.Story().Session()->CurrentMode().density, "spacious");
}

TEST_F(WideToolbarTest, TheUiPillPicksTheInterfaceSize) {
  input_.Frames(3);
  input_.Click(kUiScalePill);
  input_.Press(ImGuiKey_DownArrow);  // from 100%
  input_.Press(ImGuiKey_Enter);
  input_.Frames(2);
  EXPECT_EQ(workbench_.State().ui_scale_percent, 110);
}

TEST_F(WideToolbarTest, TheSearchFieldOpensThePalette) {
  input_.Frames(3);
  input_.Click(kSearchField);
  input_.Frames(2);
  EXPECT_TRUE(Shown("##command-palette"));
}

}  // namespace
}  // namespace dsb::app_ui
