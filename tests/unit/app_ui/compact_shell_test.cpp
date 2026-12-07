#include <array>
#include <cstddef>
#include <string>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/app_ui/touch_point.h"
#include "dsb/image/image.h"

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

// Whether nothing crosses the edges between the bottom bar's items: each edge's pixels, the bar's
// height down, are all alike.
bool BarItemEdgesAreClear(const Image& image) {
  const ImGuiWindow& bar =
      dsb::testing::Found(ImGui::FindWindowByName("##bottom-bar"), "##bottom-bar window");
  constexpr int kItems = 5;
  const int top = static_cast<int>(bar.Pos.y) + 1;  // below the bar's top rule
  const int bottom = static_cast<int>(bar.Pos.y + bar.Size.y);
  for (int edge = 1; edge < kItems; ++edge) {
    const int x = static_cast<int>(bar.Pos.x + (bar.Size.x * static_cast<float>(edge) / kItems));
    for (int y = top; y < bottom; ++y) {
      if (image.At(x, y) != image.At(x, top)) {
        return false;
      }
    }
  }
  return true;
}

// At twice the size a label such as "Controls" is wider than its fifth of the screen.
TEST_F(CompactShellTest, TheBottomBarKeepsItsItemsApartAtTwiceTheSize) {
  workbench_.State().ui_scale_percent = 200;
  input_.Frames(3);
  EXPECT_TRUE(BarItemEdgesAreClear(Rendered()));
  input_.Click(BarItem(2));
  EXPECT_EQ(workbench_.State().compact_view, "controls");
}

// A tap on the top bar's title shows the story list, where the canvas is not drawn to give up
// the keyboard: the press has moved the focus off it already, so the workbench's shortcuts work.
TEST_F(CompactShellTest, ATapOnTheTitleLeavesTheKeyboardToTheWorkbench) {
  input_.Frames(3);
  input_.Click(ImVec2(kPhoneWidth * 0.5F, kPhoneHeight * 0.5F));  // the story, centred
  ASSERT_TRUE(workbench_.State().canvas_has_input);
  const TopBarLayout bar = TopBar();
  input_.Click(ImVec2((bar.title_min.x + bar.title_max.x) * 0.5F,
                      (bar.title_min.y + bar.title_max.y) * 0.5F));
  input_.Frames(2);
  EXPECT_EQ(workbench_.State().compact_view, "sidebar");
  EXPECT_FALSE(workbench_.State().canvas_has_input);
}

// The canvas can go out of sight without the focus moving, as when a window narrowed past the
// compact width shows another view: the workbench's shortcuts used to stay off until it came back.
TEST_F(CompactShellTest, ACanvasOutOfSightLeavesTheKeyboardToTheWorkbench) {
  input_.Frames(3);
  input_.Click(ImVec2(kPhoneWidth * 0.5F, kPhoneHeight * 0.5F));  // the story, centred
  ASSERT_TRUE(workbench_.State().canvas_has_input);
  workbench_.State().compact_view = "controls";
  input_.Frames(2);
  EXPECT_FALSE(Shown("##compact-canvas"));
  EXPECT_FALSE(workbench_.State().canvas_has_input);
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

// A sheet left open when the layout turns wide is no longer drawn, so it cannot close: it must
// not keep the workbench's shortcuts off.
TEST_F(CompactShellTest, ShortcutsWorkAgainWhenTheWindowWidensUnderAnOpenSheet) {
  input_.Frames(3);
  input_.Click(BarItem(4));  // More
  input_.Frames(2);
  ASSERT_TRUE(Shown("##more"));
  ImGui::GetIO().DisplaySize = ImVec2(1280.0F, 800.0F);
  input_.Frames(3);
  ASSERT_EQ(workbench_.State().layout, LayoutClass::kDesktop);
  input_.Press(dsb::testing::WithCtrl(ImGuiKey_K));
  input_.Frames(2);
  EXPECT_TRUE(ImGui::GetIO().WantTextInput);  // the palette's field has the keyboard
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

TEST_F(CompactShellTest, TwoFingersOnTheCanvasZoomIn) {
  input_.Frames(3);
  using Phase = TouchPoint::Phase;
  const float y = 420.0F;
  workbench_.Touch({.phase = Phase::kDown, .finger = 1, .x = 150.0F, .y = y, .time = 1.0});
  workbench_.Touch({.phase = Phase::kDown, .finger = 2, .x = 240.0F, .y = y, .time = 1.0});
  input_.Frames(2);
  for (int step = 1; step <= 5; ++step) {
    const float spread = 10.0F * static_cast<float>(step);
    const double time = 1.0 + (0.02 * step);
    workbench_.Touch(
        {.phase = Phase::kMove, .finger = 1, .x = 150.0F - spread, .y = y, .time = time});
    workbench_.Touch(
        {.phase = Phase::kMove, .finger = 2, .x = 240.0F + spread, .y = y, .time = time});
    input_.Frames(1);
  }
  workbench_.Touch({.phase = Phase::kUp, .finger = 1, .x = 100.0F, .y = y, .time = 1.2});
  workbench_.Touch({.phase = Phase::kUp, .finger = 2, .x = 290.0F, .y = y, .time = 1.2});
  input_.Frames(3);
  EXPECT_FALSE(workbench_.State().canvas.fit);
  EXPECT_NEAR(workbench_.State().canvas.zoom, 190.0F / 90.0F, 0.01F);  // fitted at 100%
}

// The window whose name holds `part`: a child's name carries its parent's before its own.
ImGuiWindow* WindowNamed(std::string_view part) {
  for (ImGuiWindow* window : ImGui::GetCurrentContext()->Windows) {
    if (window->WasActive && std::string_view(window->Name).find(part) != std::string_view::npos) {
      return window;
    }
  }
  return nullptr;
}

TEST_F(CompactShellTest, OnlyAWideTableScrollsSideways) {
  workbench_.State().selected_story_id = "display-status-badge--warning";
  workbench_.State().touch = true;
  input_.Frames(3);
  input_.Click(BarItem(3));  // Docs
  input_.Frames(4);
  const ImGuiWindow* table = WindowNamed("##props-scroll");
  ASSERT_NE(table, nullptr) << "the props table is wider than a phone";
  const ImGuiWindow* page = table->ParentWindow;
  EXPECT_GT(table->ScrollMax.x, 0.0F);
  EXPECT_FLOAT_EQ(page->ScrollMax.x, 0.0F) << "the text around it keeps the page's width";
  using Phase = TouchPoint::Phase;
  const float y = table->Pos.y + 60.0F;
  workbench_.Touch({.phase = Phase::kDown, .finger = 1, .x = 300.0F, .y = y, .time = 1.0});
  input_.Frames(2);
  for (int step = 1; step <= 6; ++step) {
    const float x = 300.0F - (20.0F * static_cast<float>(step));
    const double time = 1.0 + (0.1 * step);  // slow: no fling after the finger lifts
    workbench_.Touch({.phase = Phase::kMove, .finger = 1, .x = x, .y = y, .time = time});
    input_.Frames(1);
  }
  workbench_.Touch({.phase = Phase::kUp, .finger = 1, .x = 180.0F, .y = y, .time = 1.7});
  input_.Frames(3);
  EXPECT_NEAR(table->Scroll.x, 120.0F, 1.0F) << "the table follows the finger";
  EXPECT_FLOAT_EQ(page->Scroll.x, 0.0F);
}

// At twice the size a component's name and its path are wider than a phone: they wrap, as the
// rest of the page does.
TEST_F(CompactShellTest, TheDocsPageKeepsItsWidthAtTwiceTheSize) {
  workbench_.State().ui_scale_percent = 200;
  workbench_.State().touch = true;
  input_.Frames(3);
  input_.Click(BarItem(3));  // Docs
  input_.Frames(4);
  const ImGuiWindow& table = dsb::testing::Found(WindowNamed("##props-scroll"), "the props table");
  const ImGuiWindow& page = *table.ParentWindow;
  // Where the last frame's items reached, clipped or not.
  EXPECT_LE(page.DC.CursorMaxPos.x, page.WorkRect.Max.x);
}

// The phone layout as a phone shows it, sized for a finger at two device pixels to a logical
// one: every view of the bottom bar in turn, the More sheet, then the mode sheet.
class CompactShellGolden : public CompactShellTest {
 protected:
  CompactShellGolden() : CompactShellTest(2.0F) {}

  void ExpectBaseline(std::string_view shot) {
    const std::string name = "app_ui/compact_" + std::string(shot) + "_"
                             + std::string(ChromeThemeName(GetParam())) + ".png";
    EXPECT_TRUE(dsb::testing::MatchesGoldenImage(name, Rendered())) << name;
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
