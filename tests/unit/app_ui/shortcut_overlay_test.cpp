#include <string>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/image/image.h"

#include "support/found.h"
#include "support/golden_image.h"
#include "support/scripted_input.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {
namespace {

class ShortcutOverlayTest : public WorkbenchUiTest {
 protected:
  using WorkbenchUiTest::WorkbenchUiTest;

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

  // How many columns the open sheet lists the groups in; 0 when it shows no table.
  static int SheetColumns() {
    ImGuiContext& context = *ImGui::GetCurrentContext();  // ImPool reads only through non-const
    for (int i = 0; i < context.Tables.GetMapSize(); ++i) {
      const ImGuiTable* table = context.Tables.TryGetMapData(i);
      if (table != nullptr && table->LastFrameActive == context.FrameCount
          && std::string_view(table->OuterWindow->Name).find("shortcut-sheet")
                 != std::string_view::npos) {
        return table->ColumnsCount;
      }
    }
    return 0;
  }
};

// A phone's sheet is too narrow for two columns: the keys of a line sat on its action.
class ShortcutOverlayOnAPhone : public ShortcutOverlayTest {
 protected:
  ShortcutOverlayOnAPhone() : ShortcutOverlayTest({.deterministic = true}, 390, 844) {}
};

TEST_F(ShortcutOverlayTest, ListsTheGroupsInTwoColumnsWhenTheyFit) {
  OpenSheet();
  EXPECT_EQ(SheetColumns(), 2);
}

// Whether the strip just left of `button`, outside its focus outline, is blank: what runs into
// the button crosses it.
bool LeftOfItIsBlank(const Image& image, const dsb::testing::ItemRect& button) {
  const float eighth = (button.max.x - button.min.x) / 8.0F;
  const int left = static_cast<int>(button.min.x - (2.0F * eighth));
  const int right = static_cast<int>(button.min.x - eighth);
  const int top = static_cast<int>(button.min.y + eighth);
  const int bottom = static_cast<int>(button.max.y - eighth);
  const Rgba8 blank = image.At(left, top);
  for (int y = top; y < bottom; ++y) {
    for (int x = left; x < right; ++x) {
      if (image.At(x, y) != blank) {
        return false;
      }
    }
  }
  return true;
}

// At twice the size the whole title is wider than the room beside the close button.
TEST_F(ShortcutOverlayOnAPhone, CutsTheTitleBeforeTheCloseButton) {
  workbench_.State().ui_scale_percent = 200;
  input_.Frames(3);
  ASSERT_TRUE(workbench_.App().commands->Run("workbench.shortcuts"));
  input_.Frames(2);
  input_.Tab();  // the close button, the sheet's only button
  EXPECT_TRUE(LeftOfItIsBlank(Rendered(), input_.FocusedRect()));
}

// At twice the size the sheet is taller than the screen: it scrolls, and ends on the screen, so
// that its last lines can be scrolled into sight.
TEST_F(ShortcutOverlayOnAPhone, EndsAboveTheScreensBottomEdgeAtTwiceTheSize) {
  workbench_.State().ui_scale_percent = 200;
  input_.Frames(3);
  ASSERT_TRUE(workbench_.App().commands->Run("workbench.shortcuts"));
  input_.Frames(2);
  const ImGuiWindow& sheet =
      dsb::testing::Found(ImGui::FindWindowByName("##shortcut-sheet"), "##shortcut-sheet window");
  EXPECT_LE(sheet.Pos.y + sheet.Size.y, ImGui::GetMainViewport()->WorkSize.y);
}

TEST_F(ShortcutOverlayOnAPhone, ListsTheGroupsInOneColumn) {
  input_.Frames(3);
  ASSERT_TRUE(workbench_.App().commands->Run("workbench.shortcuts"));
  input_.Frames(2);
  EXPECT_EQ(SheetColumns(), 1);
}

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
      "app_ui/shortcut_sheet_" + std::string(ChromeThemeName(GetParam())) + ".png", Rendered()));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, ShortcutOverlayGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
