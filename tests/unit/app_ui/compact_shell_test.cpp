#include <array>
#include <cstddef>
#include <string>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "support/golden_image.h"
#include "support/scripted_input.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {
namespace {

constexpr int kPhoneWidth = 390;  // logical pixels, as a phone's browser reports them
constexpr int kPhoneHeight = 844;
constexpr float kBarHeight = 56.0F;

// The workbench on a phone-sized window: compact, with or without a finger.
class CompactShellTest : public WorkbenchUiTest {
 protected:
  explicit CompactShellTest(float scale = 1.0F)
      : WorkbenchUiTest({.deterministic = true}, static_cast<int>(kPhoneWidth * scale),
                        static_cast<int>(kPhoneHeight * scale), scale),
        scale_(scale) {}

  // The centre of the bottom bar's item `index`: Stories, Canvas, Controls, Docs, More.
  [[nodiscard]] ImVec2 BarItem(int index) const {
    const float width = static_cast<float>(kPhoneWidth) / 5.0F;
    return {((static_cast<float>(index) + 0.5F) * width) * scale_,
            (static_cast<float>(kPhoneHeight) - (kBarHeight * 0.5F)) * scale_};
  }

  static bool Shown(const char* window) {
    const ImGuiWindow* found = ImGui::FindWindowByName(window);
    return found != nullptr && found->WasActive;
  }

  float scale_;
};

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

// The phone layout as a phone shows it: 390 x 844 logical pixels at three pixels each, every
// view of the bottom bar in turn, the More sheet last.
class CompactShellGolden : public CompactShellTest {
 protected:
  CompactShellGolden() : CompactShellTest(3.0F) {}
};

TEST_P(CompactShellGolden, MatchesTheBaselines) {
  workbench_.State().chrome_theme = GetParam();
  workbench_.State().selected_story_id = "display-status-badge--warning";
  input_.Frames(3);
  static constexpr std::array<const char*, 5> kViews = {"stories", "canvas", "controls", "docs",
                                                        "more"};
  for (std::size_t item = 0; item < kViews.size(); ++item) {
    input_.Click(BarItem(static_cast<int>(item)));
    input_.Frames(4);
    const std::string name = "app_ui/compact_" + std::string(kViews.at(item)) + "_"
                             + std::string(ChromeThemeName(GetParam())) + ".png";
    EXPECT_TRUE(dsb::testing::MatchesGoldenImage(name, ui_.Render())) << name;
  }
}

std::string ThemeName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, CompactShellGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeName);

}  // namespace
}  // namespace dsb::app_ui
