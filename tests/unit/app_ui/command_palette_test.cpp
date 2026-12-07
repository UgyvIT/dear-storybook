#include <string>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "support/found.h"
#include "support/golden_image.h"
#include "support/scripted_input.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {
namespace {

using dsb::testing::WithCtrl;

class CommandPaletteTest : public WorkbenchUiTest {
 protected:
  using WorkbenchUiTest::WorkbenchUiTest;

  // Opens the palette with Ctrl+K and gives its field the keyboard.
  void OpenPalette() {
    input_.Frames(3);
    input_.Press(WithCtrl(ImGuiKey_K));
    input_.Frames(2);
  }

  // The centre of row `index` of the `rows` rows the palette lists, as the last frame laid them
  // out: they fill its list from the top, one height each. The list is measured a frame after
  // the query changed it.
  static ImVec2 RowCentre(int index, int rows) {
    for (const ImGuiWindow* window : ImGui::GetCurrentContext()->Windows) {
      const std::string_view name = window->Name;
      if (window->Active && name.starts_with("##command-palette/rows_")) {
        const float height = window->ContentSize.y / static_cast<float>(rows);
        return {(window->InnerRect.Min.x + window->InnerRect.Max.x) * 0.5F,
                window->DC.CursorStartPos.y + (height * (static_cast<float>(index) + 0.5F))};
      }
    }
    ADD_FAILURE() << "the palette lists no rows";
    return {};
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

TEST_F(CommandPaletteTest, ClickingARowRunsIt) {
  OpenPalette();
  input_.Type("status badge");  // Default, Warning, Long text
  input_.Frames(1);
  input_.Click(RowCentre(1, 3));
  input_.Frames(2);
  EXPECT_EQ(workbench_.State().selected_story_id, "display-status-badge--warning");
  EXPECT_FALSE(ImGui::GetIO().WantTextInput);  // closed
}

// The mouse selects the row it moves onto, so that Enter runs what it points at.
TEST_F(CommandPaletteTest, TheMouseSelectsTheRowItPointsAt) {
  OpenPalette();
  input_.Type("status badge");
  input_.Frames(1);
  const ImVec2 row = RowCentre(2, 3);
  input_.MoveMouse(ImVec2(row.x, row.y - 1.0F));  // a mouse that was somewhere already
  input_.MoveMouse(row);
  input_.Frames(1);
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

// A phone at twice the size: the palette is narrower than its footer's three hints.
class CommandPaletteOnAPhone : public CommandPaletteTest {
 protected:
  CommandPaletteOnAPhone() : CommandPaletteTest({.deterministic = true}, 390, 844) {}
};

TEST_F(CommandPaletteOnAPhone, KeepsEverythingInsideItAtTwiceTheSize) {
  workbench_.State().ui_scale_percent = 200;
  input_.Frames(3);
  ASSERT_TRUE(workbench_.App().commands->Run("workbench.command-palette"));
  input_.Frames(2);
  const ImGuiWindow& palette =
      dsb::testing::Found(ImGui::FindWindowByName("##command-palette"), "##command-palette window");
  // Where the last frame's items reached, clipped or not.
  EXPECT_LE(palette.DC.CursorMaxPos.x, palette.WorkRect.Max.x);
  // Its list scrolls, never the palette, whose field and footer stay in sight.
  EXPECT_EQ(palette.ScrollMax.y, 0.0F);
  EXPECT_LE(palette.Pos.y + palette.Size.y, ImGui::GetMainViewport()->WorkSize.y);
}

class CommandPaletteGolden : public CommandPaletteTest {};

TEST_P(CommandPaletteGolden, MatchesTheBaseline) {
  workbench_.State().chrome_theme = GetParam();
  OpenPalette();
  input_.Type("st");
  input_.Frames(2);
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(
      "app_ui/command_palette_" + std::string(ChromeThemeName(GetParam())) + ".png", Rendered()));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, CommandPaletteGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
