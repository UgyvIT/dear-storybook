#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "layout_class.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {
namespace {

constexpr int kNarrowestDesktop = static_cast<int>(kCompactWidth);
constexpr float kGroupGap = 20.0F;  // between the toolbar's groups, at scale 1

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

  static bool Shown(const char* window) {
    const ImGuiWindow* found = ImGui::FindWindowByName(window);
    return found != nullptr && found->WasActive;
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

}  // namespace
}  // namespace dsb::app_ui
