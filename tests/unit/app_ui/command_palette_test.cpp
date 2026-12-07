#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "support/golden_image.h"
#include "support/scripted_input.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {
namespace {

using dsb::testing::WithCtrl;

class CommandPaletteTest : public WorkbenchUiTest {
 protected:
  // Opens the palette with Ctrl+K and gives its field the keyboard.
  void OpenPalette() {
    input_.Frames(3);
    input_.Press(WithCtrl(ImGuiKey_K));
    input_.Frames(2);
  }
};

TEST_F(CommandPaletteTest, CtrlKPutsTheKeyboardInThePalette) {
  OpenPalette();
  EXPECT_TRUE(ImGui::GetIO().WantTextInput);
}

TEST_F(CommandPaletteTest, EnterRunsTheBestMatchingCommand) {
  OpenPalette();
  input_.Type("grid");
  input_.Press(ImGuiKey_Enter);
  input_.Frames(1);
  EXPECT_TRUE(workbench_.State().canvas.grid);
  EXPECT_FALSE(ImGui::GetIO().WantTextInput);  // closed
}

TEST_F(CommandPaletteTest, OpensAStory) {
  OpenPalette();
  input_.Type("long");
  input_.Press(ImGuiKey_Enter);
  input_.Frames(2);
  EXPECT_EQ(workbench_.State().selected_story_id, "display-status-badge--long-text");
}

TEST_F(CommandPaletteTest, ArrowsMoveTheSelection) {
  OpenPalette();
  input_.Type("status badge");  // Default, Warning, Long text, in that order
  input_.Press(ImGuiKey_DownArrow);
  input_.Press(ImGuiKey_Enter);
  input_.Frames(2);
  EXPECT_EQ(workbench_.State().selected_story_id, "display-status-badge--warning");
}

TEST_F(CommandPaletteTest, UpWrapsToTheLastRow) {
  OpenPalette();
  input_.Type("status badge");
  input_.Press(ImGuiKey_UpArrow);
  input_.Press(ImGuiKey_Enter);
  input_.Frames(2);
  EXPECT_EQ(workbench_.State().selected_story_id, "display-status-badge--long-text");
}

// With no row to move to or run, the arrows and Enter leave the palette open for another query.
TEST_F(CommandPaletteTest, WaitsForAnotherQueryWhenNothingMatches) {
  OpenPalette();
  const std::string story = workbench_.State().selected_story_id;
  input_.Type("zqxj");
  input_.Press(ImGuiKey_DownArrow);
  input_.Press(ImGuiKey_UpArrow);
  input_.Press(ImGuiKey_Enter);
  input_.Frames(2);
  EXPECT_EQ(workbench_.State().selected_story_id, story);
  EXPECT_TRUE(ImGui::GetIO().WantTextInput);
  for (int i = 0; i < 4; ++i) {
    input_.Press(ImGuiKey_Backspace);
  }
  input_.Type("grid");
  input_.Press(ImGuiKey_Enter);
  input_.Frames(1);
  EXPECT_TRUE(workbench_.State().canvas.grid);
}

TEST_F(CommandPaletteTest, EscapeClosesWithoutRunning) {
  OpenPalette();
  input_.Type("grid");
  input_.Press(ImGuiKey_Escape);
  input_.Frames(2);
  EXPECT_FALSE(workbench_.State().canvas.grid);
  EXPECT_FALSE(ImGui::GetIO().WantTextInput);
}

TEST_F(CommandPaletteTest, CtrlKClosesItAgain) {
  OpenPalette();
  input_.Press(WithCtrl(ImGuiKey_K));
  input_.Frames(2);
  EXPECT_FALSE(ImGui::GetIO().WantTextInput);
  // And opens it once more, rather than toggling twice in one press.
  input_.Press(WithCtrl(ImGuiKey_K));
  input_.Frames(2);
  EXPECT_TRUE(ImGui::GetIO().WantTextInput);
}

TEST_F(CommandPaletteTest, ClickingBesideItClosesIt) {
  OpenPalette();
  input_.Click(ImVec2(40.0F, 760.0F));
  input_.Frames(2);
  EXPECT_FALSE(ImGui::GetIO().WantTextInput);
}

class CommandPaletteGolden : public CommandPaletteTest {};

TEST_P(CommandPaletteGolden, MatchesTheBaseline) {
  workbench_.State().chrome_theme = GetParam();
  OpenPalette();
  input_.Type("st");
  input_.Frames(2);
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(
      "app_ui/command_palette_" + std::string(ChromeThemeName(GetParam())) + ".png", ui_.Render()));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, CommandPaletteGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
