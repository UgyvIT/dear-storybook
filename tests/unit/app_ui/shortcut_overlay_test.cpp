#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "support/golden_image.h"
#include "support/scripted_input.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {
namespace {

class ShortcutOverlayTest : public WorkbenchUiTest {
 protected:
  void OpenSheet() {
    input_.Frames(3);
    input_.Press(ImGuiKey_F1);
    input_.Frames(2);
  }

  // Whether the workbench's shortcuts reach their commands: G toggles the grid.
  bool ShortcutsWork() {
    const bool before = workbench_.State().canvas.grid;
    input_.Press(ImGuiKey_G);
    input_.Frames(1);
    return workbench_.State().canvas.grid != before;
  }
};

TEST_F(ShortcutOverlayTest, HoldsTheKeyboardWhileOpen) {
  OpenSheet();
  EXPECT_FALSE(ShortcutsWork());
}

TEST_F(ShortcutOverlayTest, EscapeClosesIt) {
  OpenSheet();
  input_.Press(ImGuiKey_Escape);
  input_.Frames(2);
  EXPECT_TRUE(ShortcutsWork());
}

TEST_F(ShortcutOverlayTest, F1ClosesIt) {
  OpenSheet();
  input_.Press(ImGuiKey_F1);
  input_.Frames(2);
  EXPECT_TRUE(ShortcutsWork());
}

TEST_F(ShortcutOverlayTest, ClickingBesideItClosesIt) {
  OpenSheet();
  input_.Click(ImVec2(20.0F, 780.0F));
  input_.Frames(2);
  EXPECT_TRUE(ShortcutsWork());
}

class ShortcutOverlayGolden : public ShortcutOverlayTest {};

TEST_P(ShortcutOverlayGolden, MatchesTheBaseline) {
  workbench_.State().chrome_theme = GetParam();
  OpenSheet();
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(
      "app_ui/shortcut_sheet_" + std::string(ChromeThemeName(GetParam())) + ".png", ui_.Render()));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, ShortcutOverlayGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
