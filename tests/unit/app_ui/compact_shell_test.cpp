#include <array>
#include <cstddef>
#include <string>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "compact_fixture.h"
#include "support/golden_image.h"
#include "support/scripted_input.h"

namespace dsb::app_ui {
namespace {

TEST_F(CompactShellTest, ShowsTheCanvasAloneWithoutTheDockSpace) {
  input_.Frames(3);
  EXPECT_EQ(workbench_.State().layout, LayoutClass::kCompact);
  EXPECT_TRUE(Shown("##compact-canvas"));
  EXPECT_TRUE(Shown("##bottom-bar"));
  EXPECT_FALSE(Shown("##dock-host"));
  EXPECT_FALSE(Shown("##status"));
}

TEST_F(CompactShellTest, TheBottomBarPicksTheView) {
  input_.Frames(3);
  input_.Click(BarItem(2));
  EXPECT_EQ(workbench_.State().compact_view, "controls");
  input_.Frames(2);
  EXPECT_TRUE(Shown("##compact-controls"));
  EXPECT_FALSE(Shown("##compact-canvas"));
  input_.Click(BarItem(3));
  EXPECT_EQ(workbench_.State().compact_view, "docs");
}

TEST_F(CompactShellTest, MoreOpensASheetWithTheOtherViews) {
  input_.Frames(3);
  input_.Click(BarItem(4));
  input_.Frames(2);
  EXPECT_TRUE(Shown("##more"));
  // The sheet's rows from the top: Code, Actions, Logs; the last ends at the window's bottom.
  const ImGuiWindow* sheet = ImGui::FindWindowByName("##more");
  ASSERT_NE(sheet, nullptr);
  const float row = 48.0F;
  input_.Click(ImVec2(100.0F, sheet->Pos.y + 8.0F + (row * 2.5F)));  // Logs
  EXPECT_EQ(workbench_.State().compact_view, "logs");
  input_.Frames(2);
  EXPECT_FALSE(Shown("##more"));
  EXPECT_TRUE(Shown("##compact-logs"));
}

TEST_F(CompactShellTest, ATapBesideTheSheetClosesIt) {
  input_.Frames(3);
  input_.Click(BarItem(4));
  input_.Frames(2);
  input_.Click(ImVec2(200.0F, 100.0F));
  input_.Frames(2);
  EXPECT_FALSE(Shown("##more"));
  EXPECT_EQ(workbench_.State().compact_view, "canvas");
}

TEST_F(CompactShellTest, AStoryPickedInTheListOpensOnTheCanvas) {
  input_.Frames(3);
  input_.Press(ImGuiKey_Slash);  // "Search stories" shows the list and its search box
  input_.Frames(3);
  EXPECT_EQ(workbench_.State().compact_view, "sidebar");
  input_.Type("warn");
  input_.Press(ImGuiKey_DownArrow);  // Display
  input_.Press(ImGuiKey_DownArrow);  // Status badge
  input_.Press(ImGuiKey_DownArrow);  // Warning
  input_.Press(ImGuiKey_Enter);
  EXPECT_EQ(workbench_.State().selected_story_id, "display-status-badge--warning");
  EXPECT_EQ(workbench_.State().compact_view, "canvas");
}

TEST_F(CompactShellTest, TheDockLayoutComesBackWhenTheWindowWidens) {
  ImGuiIO& io = ImGui::GetIO();
  io.DisplaySize = ImVec2(1280.0F, 800.0F);
  input_.Frames(3);
  const ImGuiWindow* canvas = ImGui::FindWindowByName("###canvas");
  ASSERT_NE(canvas, nullptr);
  const ImGuiID docked = canvas->DockId;
  ASSERT_NE(docked, 0U);
  io.DisplaySize = ImVec2(static_cast<float>(kPhoneWidth), static_cast<float>(kPhoneHeight));
  input_.Frames(5);
  EXPECT_EQ(workbench_.State().layout, LayoutClass::kCompact);
  io.DisplaySize = ImVec2(1280.0F, 800.0F);
  input_.Frames(3);
  EXPECT_EQ(workbench_.State().layout, LayoutClass::kDesktop);
  EXPECT_EQ(canvas->DockId, docked);
  EXPECT_TRUE(Shown("##dock-host"));
}

// The phone layout as a phone shows it, sized for a finger at two device pixels to a logical
// one: every view of the bottom bar in turn, the More sheet, then the mode sheet.
class CompactShellGolden : public CompactShellTest {
 protected:
  CompactShellGolden() : CompactShellTest(2.0F) {}

  void ExpectBaseline(std::string_view shot) {
    const std::string name = "app_ui/compact_" + std::string(shot) + "_"
                             + std::string(ChromeThemeName(GetParam())) + ".png";
    EXPECT_TRUE(dsb::testing::MatchesGoldenImage(name, ui_.Render())) << name;
  }
};

TEST_P(CompactShellGolden, MatchesTheBaselines) {
  workbench_.State().chrome_theme = GetParam();
  workbench_.State().selected_story_id = "display-status-badge--warning";
  workbench_.State().touch = true;  // sized for a finger, as on a phone
  input_.Frames(3);
  static constexpr std::array<std::string_view, 5> kViews = {"stories", "canvas", "controls",
                                                             "docs", "more"};
  for (std::size_t item = 0; item < kViews.size(); ++item) {
    input_.Click(BarItem(static_cast<int>(item)));
    input_.Frames(4);
    ExpectBaseline(kViews.at(item));
  }
  input_.Click(ImVec2(100.0F * scale_, 200.0F * scale_));  // beside the More sheet
  input_.Click(TopBarButton(0));
  input_.Frames(4);
  ExpectBaseline("mode");
}

std::string ThemeName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, CompactShellGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeName);

}  // namespace
}  // namespace dsb::app_ui
